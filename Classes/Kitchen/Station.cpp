#include "Station.h"

#include <utility>

#include "Player.h"

namespace kitchen {

    namespace {
        // 一条"允许上炉"的规则：食材种类 + 必须处于的加工状态。
        struct CookRule {
            FoodType type;
            FoodState state;
        };

        // 炉子接收的组合。新增食材若要允许加热，只在这张表里加一行，
        // 不需要回来改任何判断逻辑。
        //   切好的番茄 -> 熟的番茄（番茄汤的原料）
        //   生土豆     -> 熟的土豆（烤土豆的原料）
        //   生牛肉     -> 熟的牛肉（牛排、番茄土豆牛腩的原料）
        // 生番茄故意不收：直接加热 5 秒会得到"熟的番茄"，
        // 看起来能交、其实是错的菜，必须在这里拦住。
        constexpr CookRule kCookableRules[] = {
            { FoodType::Tomato, FoodState::Chopped },
            { FoodType::Potato, FoodState::Raw },
            { FoodType::Beef, FoodState::Raw },
        };

        // 查表判断这份食材能否放进炉子。只做查询，不改变任何状态。
        bool IsCookable(const Ingredient& food) {
            for (const CookRule& rule : kCookableRules) {
                if (rule.type == food.type && rule.state == food.state) {
                    return true;
                }
            }
            return false;
        }

        // 能被切配台切开的食材。牛肉故意不在表里：没有任何菜谱使用
        // "切牛肉"，切了只会产出没有用途的道具，所以在放上砧板那一步就拦住。
        constexpr FoodType kCuttableTypes[] = {
            FoodType::Tomato,
            FoodType::Lettuce,
            FoodType::Potato,
        };

        // 只有生食材能切；熟的和焦的再切没有意义。
        bool IsCuttable(const Ingredient& food) {
            if (food.state != FoodState::Raw) {
                return false;
            }
            for (const FoodType type : kCuttableTypes) {
                if (type == food.type) {
                    return true;
                }
            }
            return false;
        }
    }  // namespace

// DONE(A): 在这里实现工位的公共行为与各类工位规则，可以按需要拆到单独文件。
// 默认的 process 给不可切配的工位返回失败，默认 update 不推进任何状态。
// 工位快照要写位置、种类、当前物品和进度。非切配台的 cutSteps 为 0，非炉子的
// heatPhase 为 None。取、放失败时保留原手持物和台面内容。
    ItemSnapshot makeIngredient(FoodType type) { return makeIngredient(type, FoodState::Raw); }

    ItemSnapshot makeIngredient(FoodType type, FoodState state) {
        ItemSnapshot item{};
        item.kind = ItemKind::Ingredient;
        item.ingredient.type = type;
        item.ingredient.state = state;
        return item;
    }

    ItemSnapshot makePlate() {
        ItemSnapshot item{};
        item.kind = ItemKind::Plate;
        // 空盘的 ingredients 保持空列表，这是接口约定里明确要求的。
        return item;
    }

    Station::Station(GridPos pos, StationKind kind) : pos_(pos), kind_(kind) {}

    // 虚析构必须有定义，否则链接期会缺符号。
    Station::~Station() = default;

    GridPos Station::position() const { return pos_; }

    StationKind Station::kind() const { return kind_; }

    // 默认实现：这里不能切，交给子类覆盖。
    ActionResult Station::process() { return ActionResult{ ActionCode::InvalidItem, 0 }; }

    // 默认实现：这个工位不需要按时间推进。
    void Station::update(double /*nowSec*/) {}

    void Station::putDownFrom(Player& player) {
        content_ = player.heldItem();
        player.clearHeldItem();
    }

    void Station::pickUpTo(Player& player) {
        player.setHeldItem(content_);
        content_ = ItemSnapshot{};
    }

    StationSnapshot Station::buildSnapshot(int cut_steps, HeatPhase phase, double elapsed) const {
        StationSnapshot snap{};
        snap.pos = pos_;
        snap.kind = kind_;
        snap.item = content_;
        snap.cutSteps = cut_steps;
        snap.heatPhase = phase;
        snap.heatElapsedSec = elapsed;
        return snap;
    }

// DONE(A): 取料箱、盘架和普通台面。
// 空手才能从取料箱取对应的 Raw 食材，或从盘架拿空盘。普通台面只有一个槽，
// 空手可以取走槽里的物品，手持物品可以放进空槽。被占用时反馈 StationOccupied。

    SupplyStation::SupplyStation(GridPos pos, StationKind kind, const ItemSnapshot& supply)
        : Station(pos, kind), supply_(supply) {
    }

    ActionResult SupplyStation::interact(Player& player, double /*nowSec*/) {
        // 手持槽只有一个，必须空手才能取货。
        if (player.heldItem().kind != ItemKind::None) {
            return ActionResult{ ActionCode::HandsFull, 0 };
        }
        player.setHeldItem(supply_);
        return ActionResult{ ActionCode::Ok, 0 };
    }

    StationSnapshot SupplyStation::snapshot() const {
        return buildSnapshot(0, HeatPhase::None, 0.0);
    }

    CounterStation::CounterStation(GridPos pos) : Station(pos, StationKind::Counter) {}

    ActionResult CounterStation::interact(Player& player, double /*nowSec*/) {
        const bool hands_empty = (player.heldItem().kind == ItemKind::None);
        const bool slot_empty = (content_.kind == ItemKind::None);

        if (slot_empty && hands_empty) {
            return ActionResult{ ActionCode::StationEmpty, 0 };
        }
        if (slot_empty) {  // 空槽 + 手持物 → 放下
            putDownFrom(player);
            return ActionResult{ ActionCode::Ok, 0 };
        }
        if (hands_empty) {  // 有物 + 空手 → 取走
            pickUpTo(player);
            return ActionResult{ ActionCode::Ok, 0 };
        }
        return ActionResult{ ActionCode::StationOccupied, 0 };
    }

    StationSnapshot CounterStation::snapshot() const {
        return buildSnapshot(0, HeatPhase::None, 0.0);
    }

// DONE(A): 切配台和炉子。
// 切配台只接收可切食材，每次 Process 增加一步，第三步变为 Chopped。
// 炉子接收切好的番茄或生土豆，放入时记录 nowSec。elapsed >= 5 秒变为 Cooked，
// elapsed >= 8 秒变为 Burnt。判断时以烧焦阈值优先，避免跨过两道阈值时状态错误。
// 还在加热时尝试取出，给出 HeatingInProgress。完成或烧焦后可取走，工位复位。
    CuttingStation::CuttingStation(GridPos pos) : Station(pos, StationKind::CuttingBoard) {}

    ActionResult CuttingStation::interact(Player& player, double /*nowSec*/) {
        const ItemSnapshot& held = player.heldItem();

        if (content_.kind == ItemKind::None) {
            if (held.kind == ItemKind::None) {
                return ActionResult{ ActionCode::StationEmpty, 0 };
            }
            // 菜板只收可切的生食材：盘放不上来，熟的和焦的没必要再切，
            // 生牛肉这类没有切配用途的也拒收。判断在 putDownFrom 之前，
            // 所以拒收时手里的东西原样留在手上。
            if (held.kind != ItemKind::Ingredient || !IsCuttable(held.ingredient)) {
                return ActionResult{ ActionCode::InvalidItem, 0 };
            }
            putDownFrom(player);
            cut_steps_ = 0;  // 新放上来的食材从第 0 刀开始
            return ActionResult{ ActionCode::Ok, 0 };
        }

        if (held.kind != ItemKind::None) {
            return ActionResult{ ActionCode::StationOccupied, 0 };
        }
        pickUpTo(player);
        cut_steps_ = 0;  // 取走等于放弃本次切配进度
        return ActionResult{ ActionCode::Ok, 0 };
    }

    ActionResult CuttingStation::process() {
        if (content_.kind != ItemKind::Ingredient) {
            return ActionResult{ ActionCode::InvalidItem, 0 };  // 台上没东西
        }
        if (content_.ingredient.state != FoodState::Raw) {
            return ActionResult{ ActionCode::InvalidItem, 0 };  // 已经切过/熟过，不能再切
        }

        ++cut_steps_;
        if (cut_steps_ >= kCutStepsToFinish) {
            cut_steps_ = kCutStepsToFinish;  // 封顶：第 4 刀不会再改变任何状态
            content_.ingredient.state = FoodState::Chopped;
            return ActionResult{ ActionCode::CutReady, 0 };
        }
        return ActionResult{ ActionCode::CutProgress, 0 };
    }

    StationSnapshot CuttingStation::snapshot() const {
        return buildSnapshot(cut_steps_, HeatPhase::None, 0.0);
    }

    StoveStation::StoveStation(GridPos pos) : Station(pos, StationKind::Stove) {}

    ActionResult StoveStation::interact(Player& player, double nowSec) {
        const ItemSnapshot& held = player.heldItem();

        if (held.kind == ItemKind::None) {
            if (content_.kind == ItemKind::None) {
                return ActionResult{ ActionCode::StationEmpty, 0 };
            }
            if (heat_phase_ == HeatPhase::Heating) {
                return ActionResult{ ActionCode::HeatingInProgress, 0 };  // 还在加热，不能取
            }
            // Ready 和 Burnt 都能取走；焦掉的食材可以拿去垃圾桶处理。
            pickUpTo(player);
            heat_phase_ = HeatPhase::None;
            heat_elapsed_sec_ = 0.0;
            placed_at_sec_ = 0.0;
            return ActionResult{ ActionCode::Ok, 0 };
        }

        if (content_.kind != ItemKind::None) {
            return ActionResult{ ActionCode::StationOccupied, 0 };
        }
        if (held.kind != ItemKind::Ingredient) {
            return ActionResult{ ActionCode::InvalidItem, 0 };  // 整盘不能上炉
        }

        // 只收表里登记过的组合（切好的番茄、生土豆）。生番茄直接放上去会在
        // 5 秒后变成"熟的番茄"，看起来能交，其实是错的，所以必须拦住。
        // 允许的组合集中在文件顶部的 kCookableRules 里，新增食材不用改这里。
        if (!IsCookable(held.ingredient)) {
            return ActionResult{ ActionCode::InvalidItem, 0 };
        }

        putDownFrom(player);
        placed_at_sec_ = nowSec;
        heat_elapsed_sec_ = 0.0;
        heat_phase_ = HeatPhase::Heating;
        return ActionResult{ ActionCode::Ok, 0 };
    }

    void StoveStation::update(double nowSec) {
        if (content_.kind != ItemKind::Ingredient) return;
        if (heat_phase_ != HeatPhase::Heating && heat_phase_ != HeatPhase::Ready) return;

        // 时间完全由外部传入，炉子自己不维护时钟，暂停时自然就停住了。
        heat_elapsed_sec_ = nowSec - placed_at_sec_;

        // 必须先判 8 秒再判 5 秒：帧间隔抖动时一帧可能跨过两个阈值，
        // 顺序反了会把一块焦炭报成成品。
        if (heat_elapsed_sec_ >= kStoveBurntSec) {
            heat_phase_ = HeatPhase::Burnt;
            content_.ingredient.state = FoodState::Burnt;
        }
        else if (heat_elapsed_sec_ >= kStoveReadySec) {
            heat_phase_ = HeatPhase::Ready;
            content_.ingredient.state = FoodState::Cooked;
        }
    }

    StationSnapshot StoveStation::snapshot() const {
        return buildSnapshot(0, heat_phase_, heat_elapsed_sec_);
    }

// DONE(A): 装盘台、垃圾桶和出餐口。
// 装盘台先放盘，手持食材才能往盘中加入一份；成功加入后才清空手持食材。
// 空手可取走整盘。没有盘或台面已满时保留原状态并给出反馈。
// 垃圾桶可丢弃手里的食材或整盘。出餐口只作为地图工位，判菜、收盘和得分由 B 协调。
    PlatingStation::PlatingStation(GridPos pos) : Station(pos, StationKind::PlatingTable) {}

    ActionResult PlatingStation::interact(Player& player, double /*nowSec*/) {
        const ItemSnapshot& held = player.heldItem();

        if (held.kind == ItemKind::None) {
            if (content_.kind == ItemKind::None) {
                return ActionResult{ ActionCode::StationEmpty, 0 };
            }
            pickUpTo(player);  // 空手取走整盘
            return ActionResult{ ActionCode::Ok, 0 };
        }

        if (held.kind == ItemKind::Plate) {
            if (content_.kind != ItemKind::None) {
                return ActionResult{ ActionCode::StationOccupied, 0 };
            }
            putDownFrom(player);  // 第一步：先把空盘放下
            return ActionResult{ ActionCode::Ok, 0 };
        }

        // 手上是食材，必须已经有盘在台上才能往里加。
        if (content_.kind != ItemKind::Plate) {
            return ActionResult{ ActionCode::NeedPlate, 0 };
        }
        // 只清手持食材，盘和已装入的食材都留在台面上，
        // 这样沙拉这种两份食材的菜可以分两次加进去。
        content_.plate.ingredients.push_back(held.ingredient);
        player.clearHeldItem();
        return ActionResult{ ActionCode::Ok, 0 };
    }

    StationSnapshot PlatingStation::snapshot() const {
        return buildSnapshot(0, HeatPhase::None, 0.0);
    }

    TrashStation::TrashStation(GridPos pos) : Station(pos, StationKind::Trash) {}

    ActionResult TrashStation::interact(Player& player, double /*nowSec*/) {
        if (player.heldItem().kind == ItemKind::None) {
            return ActionResult{ ActionCode::EmptyHands, 0 };
        }
        player.clearHeldItem();  // 食材和整盘都直接销毁
        return ActionResult{ ActionCode::Ok, 0 };
    }

    StationSnapshot TrashStation::snapshot() const {
        return buildSnapshot(0, HeatPhase::None, 0.0);
    }

    ServeStation::ServeStation(GridPos pos) : Station(pos, StationKind::Serve) {}

    ActionResult ServeStation::interact(Player& player, double /*nowSec*/) {
        // B 会先用 stationAhead() 认出出餐口并自己走出餐流程，
        // 正常流程下不会调到这里。返回 Ok 只是兜底，绝不能在这里动玩家的盘。
        (void)player;
        return ActionResult{ ActionCode::Ok, 0 };
    }

    StationSnapshot ServeStation::snapshot() const {
        return buildSnapshot(0, HeatPhase::None, 0.0);
    }

    std::unique_ptr<Station> makeStation(GridPos pos, char symbol) {
        switch (symbol) {
        case 'T':
            return std::make_unique<SupplyStation>(pos, StationKind::TomatoBox,
                makeIngredient(FoodType::Tomato));
        case 'L':
            return std::make_unique<SupplyStation>(pos, StationKind::LettuceBox,
                makeIngredient(FoodType::Lettuce));
        case 'P':
            return std::make_unique<SupplyStation>(pos, StationKind::PotatoBox,
                makeIngredient(FoodType::Potato));
        case 'M':
            return std::make_unique<SupplyStation>(pos, StationKind::BeefBox,
                makeIngredient(FoodType::Beef));
        case 'B':
            return std::make_unique<SupplyStation>(pos, StationKind::PlateRack, makePlate());
        case 'C':
            return std::make_unique<CuttingStation>(pos);
        case 'H':
            return std::make_unique<StoveStation>(pos);
        case 'A':
            return std::make_unique<PlatingStation>(pos);
        case 'W':
            return std::make_unique<CounterStation>(pos);
        case 'S':
            return std::make_unique<ServeStation>(pos);
        case 'X':
            return std::make_unique<TrashStation>(pos);
        default:
            return nullptr;  // '#' 墙、'.' 地面和其他未知字符都不生成工位
        }
    }

} // namespace kitchen
// 首轮自验：切番茄三次才成功；第 5 秒可取熟食、第 8 秒取到烧焦食材；
// 失败的放置不会吞物品。成功装盘后，食材只在盘里出现一次。
