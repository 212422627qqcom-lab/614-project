// A 模块的独立测试驱动：不依赖 Cocos2d-x，也不需要 SDK，只用标准库。
// 覆盖两条主线：完整做一份番茄汤的流程，以及炉子的 5 秒 / 8 秒阈值。

#include <cstdio>
#include <string>

#include "../Classes/Kitchen/KitchenWorld.h"

namespace {

    int g_failures = 0;

    void check(bool condition, const std::string& what) {
        std::printf("%s %s\n", condition ? "[ OK ]" : "[FAIL]", what.c_str());
        if (!condition) ++g_failures;
    }

    // 沿某方向连走若干格，每一步都要求成功，否则记一次失败。
    void walk(kitchen::KitchenWorld& world, kitchen::Direction dir, int steps) {
        for (int i = 0; i < steps; ++i) {
            const kitchen::ActionResult result = world.move(dir);
            if (result.code != kitchen::ActionCode::Ok) {
                std::printf("[FAIL] 移动被意外阻挡 dir=%d step=%d\n", static_cast<int>(dir), i);
                ++g_failures;
            }
        }
    }

    // 原地转身：朝目标方向走一步。调用前必须确认那一格是工位或墙，
    // 否则玩家会真的走过去。测试里所有用到它的位置都符合这个前提。
    void face(kitchen::KitchenWorld& world, kitchen::Direction dir) { world.move(dir); }

    const kitchen::StationSnapshot* findStation(const kitchen::KitchenSnapshot& snap,
        kitchen::StationKind kind) {
        for (const kitchen::StationSnapshot& station : snap.stations) {
            if (station.kind == kind) return &station;
        }
        return nullptr;
    }

    void testFullTomatoSoup() {
        std::printf("\n=== 完整流程：做一份番茄汤 ===\n");

        kitchen::KitchenLayout layout{};
        layout.tiles = {
            "########",
            "#TPC.HB#",
            "#......#",
            "#A.S..X#",
            "########",
        };
        layout.spawn = kitchen::GridPos{ 2, 1 };
        layout.initialFacing = kitchen::Direction::Up;

        kitchen::KitchenWorld world;
        world.reset(layout);

        // 1. 重置后的初始状态
        kitchen::KitchenSnapshot snap = world.snapshot();
        check(snap.playerPos == (kitchen::GridPos{ 2, 1 }), "reset: 玩家回到出生点");
        check(snap.facing == kitchen::Direction::Up, "reset: 朝向为 initialFacing");
        check(snap.heldItem.kind == kitchen::ItemKind::None, "reset: 空手");
        check(static_cast<int>(snap.stations.size()) == 8, "reset: 按地图生成 8 个工位");

        // 2. 撞墙只转向，位置不变
        const kitchen::ActionResult blocked = world.move(kitchen::Direction::Left);
        check(blocked.code == kitchen::ActionCode::Blocked, "撞墙返回 Blocked");
        snap = world.snapshot();
        check(snap.playerPos == (kitchen::GridPos{ 2, 1 }), "撞墙后位置不变");
        check(snap.facing == kitchen::Direction::Left, "撞墙后朝向已更新");

        // 3. 工位格同样阻挡移动
        world.move(kitchen::Direction::Up);  // (1,1) 是番茄箱
        check(world.stationAhead() == kitchen::StationKind::TomatoBox, "stationAhead 识别出番茄箱");

        // 4. 去盘架取空盘，再放到装盘台
        walk(world, kitchen::Direction::Right, 5);  // (2,6)
        face(world, kitchen::Direction::Up);        // (1,6) 是盘架
        check(world.stationAhead() == kitchen::StationKind::PlateRack, "stationAhead 识别出盘架");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "从盘架取到一只空盘");
        snap = world.snapshot();
        check(snap.heldItem.kind == kitchen::ItemKind::Plate, "手上是一只盘");
        check(snap.heldItem.plate.ingredients.empty(), "空盘里没有食材");

        walk(world, kitchen::Direction::Left, 5);  // (2,1)
        face(world, kitchen::Direction::Down);      // (3,1) 是装盘台
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "空盘放到装盘台");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "放盘后空手");

        // 5. 取番茄；手满时再次取料必须失败且不覆盖原物品
        face(world, kitchen::Direction::Up);  // (1,1) 是番茄箱
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "取到一份生番茄");
        snap = world.snapshot();
        check(snap.heldItem.ingredient.state == kitchen::FoodState::Raw, "取到的是生食材");
        check(world.interact(0.0).code == kitchen::ActionCode::HandsFull, "手满再取料返回 HandsFull");
        check(world.snapshot().heldItem.ingredient.type == kitchen::FoodType::Tomato,
            "手上仍然是那份番茄");

        // 6. 到切配台放下，切三下，再取走
        walk(world, kitchen::Direction::Right, 2);  // (2,3)
        face(world, kitchen::Direction::Up);        // (1,3) 是切配台
        check(world.stationAhead() == kitchen::StationKind::CuttingBoard, "stationAhead 识别出切配台");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "生番茄放到切配台");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "放下后空手");
        check(world.process().code == kitchen::ActionCode::CutProgress, "第 1 刀 CutProgress");
        check(world.process().code == kitchen::ActionCode::CutProgress, "第 2 刀 CutProgress");
        check(world.process().code == kitchen::ActionCode::CutReady, "第 3 刀 CutReady");
        check(world.process().code == kitchen::ActionCode::InvalidItem, "第 4 刀不再推进状态");

        snap = world.snapshot();
        const kitchen::StationSnapshot* board =
            findStation(snap, kitchen::StationKind::CuttingBoard);
        check(board != nullptr && board->cutSteps == 3, "切配台进度停在 3");
        check(board != nullptr && board->item.ingredient.state == kitchen::FoodState::Chopped,
            "台面食材已变为 Chopped");

        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "取走切好的番茄");
        check(world.snapshot().heldItem.ingredient.state == kitchen::FoodState::Chopped,
            "手上是 Chopped 番茄");

        // 7. 上炉，验证 5 秒变熟、加热中不可取
        walk(world, kitchen::Direction::Right, 2);  // (2,5)
        face(world, kitchen::Direction::Up);        // (1,5) 是炉子
        check(world.stationAhead() == kitchen::StationKind::Stove, "stationAhead 识别出炉子");
        check(world.interact(10.0).code == kitchen::ActionCode::Ok, "切好的番茄可以上炉");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "上炉后空手");

        world.update(14.0);  // 已加热 4 秒
        check(world.interact(14.0).code == kitchen::ActionCode::HeatingInProgress, "加热 4 秒时取出被拒");

        world.update(15.2);  // 已加热 5.2 秒
        check(world.interact(15.2).code == kitchen::ActionCode::Ok, "加热满 5 秒后可以取出");
        check(world.snapshot().heldItem.ingredient.state == kitchen::FoodState::Cooked,
            "取出的是 Cooked 番茄");

        // 8. 回装盘台：先加一份进盘，再取走整盘
        walk(world, kitchen::Direction::Left, 4);  // (2,1)
        face(world, kitchen::Direction::Down);      // (3,1) 是装盘台
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "熟番茄加进盘里");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "加完食材后空手");

        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "取走整盘");
        snap = world.snapshot();
        check(snap.heldItem.kind == kitchen::ItemKind::Plate, "手上是一盘菜");
        check(static_cast<int>(snap.heldItem.plate.ingredients.size()) == 1,
            "盘里只有一份食材，没有重复");

        // 9. 走到出餐口：A 只负责识别，交付判定由 B 完成
        walk(world, kitchen::Direction::Right, 2);  // (2,3)
        face(world, kitchen::Direction::Down);      // (3,3) 是出餐口
        check(world.stationAhead() == kitchen::StationKind::Serve, "stationAhead 识别出出餐口");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "出餐口交互不改变状态");

        // 10. 读盘不清手，收盘调用才清手
        kitchen::Plate plate{};
        check(world.tryGetHeldPlate(plate), "tryGetHeldPlate 读到餐盘");
        check(static_cast<int>(plate.ingredients.size()) == 1, "读到的一份食材");
        check(plate.ingredients[0].type == kitchen::FoodType::Tomato &&
            plate.ingredients[0].state == kitchen::FoodState::Cooked,
            "读到的是熟番茄");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::Plate,
            "读取后玩家仍然端着原盘");

        world.consumeHeldPlate();
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "收盘后空手");
        check(!world.tryGetHeldPlate(plate), "空手时 tryGetHeldPlate 返回 false");
    }

    void testStoveThresholds() {
        std::printf("\n=== 炉子细节：拒收生番茄、垃圾桶与 8 秒烧焦 ===\n");

        kitchen::KitchenLayout layout{};
        layout.tiles = {
            "#####",
            "#HTP#",
            "#...#",
            "#X..#",
            "#####",
        };
        layout.spawn = kitchen::GridPos{ 2, 1 };
        layout.initialFacing = kitchen::Direction::Up;

        kitchen::KitchenWorld world;
        world.reset(layout);

        // 1. 空炉子 + 空手 → StationEmpty
        face(world, kitchen::Direction::Up);  // (1,1) 是炉子
        check(world.interact(0.0).code == kitchen::ActionCode::StationEmpty,
            "空炉子空手交互返回 StationEmpty");

        // 2. 取一份生番茄：(1,2) 是番茄箱，站在 (2,2) 朝上
        walk(world, kitchen::Direction::Right, 1);  // (2,2)
        face(world, kitchen::Direction::Up);
        check(world.stationAhead() == kitchen::StationKind::TomatoBox, "stationAhead 识别出番茄箱");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "取到一份生番茄");

        // 3. 生番茄不能上炉，且失败不能吞掉手持物
        walk(world, kitchen::Direction::Left, 1);  // (2,1)
        face(world, kitchen::Direction::Up);        // 炉子
        check(world.interact(0.0).code == kitchen::ActionCode::InvalidItem, "生番茄不能上炉");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::Ingredient,
            "上炉失败没有吞掉手里的番茄");

        // 4. 把生番茄丢进垃圾桶：(3,1) 是垃圾桶，站在 (3,2) 朝左
        walk(world, kitchen::Direction::Right, 1);  // (2,2)
        walk(world, kitchen::Direction::Down, 1);   // (3,2)
        face(world, kitchen::Direction::Left);       // (3,1) 是垃圾桶
        check(world.stationAhead() == kitchen::StationKind::Trash, "stationAhead 识别出垃圾桶");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "垃圾桶丢弃手持物");
        check(world.snapshot().heldItem.kind == kitchen::ItemKind::None, "丢弃后空手");

        // 5. 取生土豆：(1,3) 是土豆箱，站在 (2,3) 朝上
        walk(world, kitchen::Direction::Right, 1);  // (3,3)
        walk(world, kitchen::Direction::Up, 1);     // (2,3)
        face(world, kitchen::Direction::Up);         // (1,3) 是土豆箱
        check(world.stationAhead() == kitchen::StationKind::PotatoBox, "stationAhead 识别出土豆箱");
        check(world.interact(0.0).code == kitchen::ActionCode::Ok, "取到一份生土豆");

        // 6. 生土豆可以上炉
        walk(world, kitchen::Direction::Left, 2);  // (2,1)
        face(world, kitchen::Direction::Up);        // 炉子
        check(world.interact(20.0).code == kitchen::ActionCode::Ok, "生土豆可以上炉");

        // 7. 4 秒还不可取，8.5 秒后烧焦但仍可取走
        world.update(24.0);
        check(world.interact(24.0).code == kitchen::ActionCode::HeatingInProgress, "加热 4 秒时取出被拒");

        world.update(28.5);
        check(world.interact(28.5).code == kitchen::ActionCode::Ok, "烧焦后仍可取出");
        check(world.snapshot().heldItem.ingredient.state == kitchen::FoodState::Burnt,
            "取出的是 Burnt 食材");
    }

}  // namespace

int main() {
    testFullTomatoSoup();
    testStoveThresholds();

    std::printf("\n==== %s：失败 %d 项 ====\n", g_failures == 0 ? "全部通过" : "存在失败",
        g_failures);
    return g_failures == 0 ? 0 : 1;
}