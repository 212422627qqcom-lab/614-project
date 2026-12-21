#include "GameScene.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "cocos2d.h"
#include "MenuScenes.h"

// 联调总开关：
//   0 = C 独立自验模式（使用内置 MockSessionBridge，不依赖 B 的 GameSession 实现）
//   1 = 团队联调模式（接入 B 的真实 GameSession；需等待 B 合并 GameSession.cpp）
#ifndef KITCHEN_USE_REAL_SESSION
#define KITCHEN_USE_REAL_SESSION 1
#endif

#if KITCHEN_USE_REAL_SESSION
#include "../Session/GameSession.h"
#endif

namespace kitchen {

namespace {

constexpr const char* kUiFont = "Microsoft YaHei";
constexpr double kUiStoveReadySec = 5.0;
constexpr double kUiStoveBurntSec = 8.0;

#if KITCHEN_USE_REAL_SESSION

class RealSessionBridge final : public ISessionBridge {
public:
    bool startLevel(int levelId) override {
        return session_.startLevel(levelId);
    }

    ActionResult dispatch(GameCommand command) override {
        return session_.dispatch(command);
    }

    std::vector<OrderExpired> update(float dtSec) override {
        return session_.update(dtSec);
    }

    GameSnapshot snapshot() const override {
        return session_.snapshot();
    }

private:
    GameSession session_;
};

#else

// 仅用于 C 独立预览与自验的轻量化模拟会话，完全遵循 interface-contract.md 规则，
// 用来验证地图绘制、切配/加热/烧焦、装盘出餐、同菜两单、暂停冻结与重开重置。
class MockSessionBridge final : public ISessionBridge {
public:
    bool startLevel(int levelId) override {
        if (levelId != 1 && levelId != 2) {
            return false;
        }
        levelId_ = levelId;
        resetCurrentLevel();
        return true;
    }

    ActionResult dispatch(GameCommand command) override {
        if (command == GameCommand::Pause) {
            if (phase_ != GamePhase::Playing) {
                return {ActionCode::InvalidPhase, 0};
            }
            phase_ = GamePhase::Paused;
            return {ActionCode::Ok, 0};
        }
        if (command == GameCommand::Resume) {
            if (phase_ != GamePhase::Paused) {
                return {ActionCode::InvalidPhase, 0};
            }
            phase_ = GamePhase::Playing;
            return {ActionCode::Ok, 0};
        }
        if (command == GameCommand::Restart) {
            if (levelId_ <= 0) {
                return {ActionCode::InvalidPhase, 0};
            }
            resetCurrentLevel();
            return {ActionCode::Ok, 0};
        }
        if (phase_ != GamePhase::Playing) {
            return {ActionCode::NotPlaying, 0};
        }

        switch (command) {
            case GameCommand::MoveUp:
                return tryMove(Direction::Up);
            case GameCommand::MoveDown:
                return tryMove(Direction::Down);
            case GameCommand::MoveLeft:
                return tryMove(Direction::Left);
            case GameCommand::MoveRight:
                return tryMove(Direction::Right);
            case GameCommand::Interact:
                return handleInteract();
            case GameCommand::Process:
                return handleProcess();
            default:
                return {ActionCode::InvalidPhase, 0};
        }
    }

    std::vector<OrderExpired> update(float dtSec) override {
        std::vector<OrderExpired> expired;
        if (phase_ != GamePhase::Playing || dtSec <= 0.0f) {
            return expired;
        }

        elapsedSec_ += static_cast<double>(dtSec);
        remainingSec_ = std::max(0.0, durationSec_ - elapsedSec_);

        // 更新所有炉子的加热与烧焦进度（与总时间同步，暂停时停止）
        for (auto& st : stations_) {
            if (st.kind == StationKind::Stove &&
                st.item.kind == ItemKind::Ingredient &&
                st.heatPhase != HeatPhase::None) {
                st.heatElapsedSec += static_cast<double>(dtSec);
                if (st.heatElapsedSec >= kUiStoveBurntSec) {
                    st.heatPhase = HeatPhase::Burnt;
                    st.item.ingredient.state = FoodState::Burnt;
                } else if (st.heatElapsedSec >= kUiStoveReadySec) {
                    st.heatPhase = HeatPhase::Ready;
                    st.item.ingredient.state = FoodState::Cooked;
                }
            }
        }

        // 更新订单倒计时，移除超时订单并只通知一次
        for (auto it = orders_.begin(); it != orders_.end();) {
            it->remainingSec -= static_cast<double>(dtSec);
            if (it->remainingSec <= 0.0) {
                expired.push_back({it->id, it->dish});
                it = orders_.erase(it);
            } else {
                ++it;
            }
        }

        if (remainingSec_ <= 0.0) {
            phase_ = GamePhase::Finished;
            passed_ = (score_ >= targetScore_);
        }
        return expired;
    }

    GameSnapshot snapshot() const override {
        GameSnapshot snap{};
        snap.levelId = levelId_;
        snap.layout = layout_;
        snap.kitchen.playerPos = playerPos_;
        snap.kitchen.facing = facing_;
        snap.kitchen.heldItem = heldItem_;
        snap.kitchen.stations = stations_;
        snap.orders = orders_;
        snap.score = score_;
        snap.targetScore = targetScore_;
        snap.remainingSec = remainingSec_;
        snap.phase = phase_;
        snap.passed = passed_;
        return snap;
    }

private:
    static ItemSnapshot emptyItem() {
        ItemSnapshot item{};
        item.kind = ItemKind::None;
        item.ingredient = {FoodType::Tomato, FoodState::Raw};
        return item;
    }

    static StationKind charToStation(char ch) {
        switch (ch) {
            case 'T': return StationKind::TomatoBox;
            case 'L': return StationKind::LettuceBox;
            case 'P': return StationKind::PotatoBox;
            case 'B': return StationKind::PlateRack;
            case 'C': return StationKind::CuttingBoard;
            case 'H': return StationKind::Stove;
            case 'A': return StationKind::PlatingTable;
            case 'W': return StationKind::Counter;
            case 'S': return StationKind::Serve;
            case 'X': return StationKind::Trash;
            default: return StationKind::None;
        }
    }

    void resetCurrentLevel() {
        elapsedSec_ = 0.0;
        score_ = 0;
        phase_ = GamePhase::Playing;
        passed_ = false;
        heldItem_ = emptyItem();
        stations_.clear();
        orders_.clear();

        if (levelId_ == 1) {
            layout_.tiles = {
                "###########",
                "#T.L.C.H.B#",
                "#.........#",
                "#....W....#",
                "#.........#",
                "#P.A.W.S.X#",
                "###########",
            };
            layout_.spawn = {3, 2};
            layout_.initialFacing = Direction::Up;
            durationSec_ = 180.0;
            targetScore_ = 80;
            // 同菜两张番茄汤订单 + 一张沙拉订单，便于验证“同菜多单各自显示、交一次只消一张”
            orders_.push_back({1, DishId::TomatoSoup,
                               {{FoodType::Tomato, FoodState::Cooked}}, 90.0});
            orders_.push_back({2, DishId::TomatoSoup,
                               {{FoodType::Tomato, FoodState::Cooked}}, 120.0});
            orders_.push_back({3, DishId::Salad,
                               {{FoodType::Tomato, FoodState::Chopped},
                                {FoodType::Lettuce, FoodState::Chopped}}, 105.0});
        } else {
            layout_.tiles = {
                "###########",
                "#T.P.C.H.H#",
                "#....#....#",
                "#..W.#.B..#",
                "#....#....#",
                "#L.A...S.X#",
                "###########",
            };
            layout_.spawn = {4, 2};
            layout_.initialFacing = Direction::Up;
            durationSec_ = 150.0;
            targetScore_ = 90;
            orders_.push_back({1, DishId::BakedPotato,
                               {{FoodType::Potato, FoodState::Cooked}}, 85.0});
            orders_.push_back({2, DishId::Salad,
                               {{FoodType::Tomato, FoodState::Chopped},
                                {FoodType::Lettuce, FoodState::Chopped}}, 100.0});
        }

        remainingSec_ = durationSec_;
        playerPos_ = layout_.spawn;
        facing_ = layout_.initialFacing;

        for (int r = 0; r < static_cast<int>(layout_.tiles.size()); ++r) {
            for (int c = 0; c < static_cast<int>(layout_.tiles[r].size()); ++c) {
                const StationKind kind = charToStation(layout_.tiles[r][c]);
                if (kind != StationKind::None) {
                    StationSnapshot st{};
                    st.pos = {r, c};
                    st.kind = kind;
                    st.item = emptyItem();
                    st.cutSteps = 0;
                    st.heatPhase = HeatPhase::None;
                    st.heatElapsedSec = 0.0;
                    stations_.push_back(st);
                }
            }
        }
    }

    GridPos aheadPos() const {
        GridPos p = playerPos_;
        switch (facing_) {
            case Direction::Up: p.row -= 1; break;
            case Direction::Down: p.row += 1; break;
            case Direction::Left: p.col -= 1; break;
            case Direction::Right: p.col += 1; break;
        }
        return p;
    }

    ActionResult tryMove(Direction dir) {
        facing_ = dir;
        const GridPos next = aheadPos();
        if (next.row < 0 || next.row >= static_cast<int>(layout_.tiles.size()) ||
            next.col < 0 || next.col >= static_cast<int>(layout_.tiles[next.row].size())) {
            return {ActionCode::Blocked, 0};
        }
        if (layout_.tiles[next.row][next.col] != '.') {
            return {ActionCode::Blocked, 0};
        }
        playerPos_ = next;
        return {ActionCode::Ok, 0};
    }

    StationSnapshot* findStationAhead() {
        const GridPos target = aheadPos();
        for (auto& st : stations_) {
            if (st.pos.row == target.row && st.pos.col == target.col) {
                return &st;
            }
        }
        return nullptr;
    }

    ActionResult handleProcess() {
        StationSnapshot* st = findStationAhead();
        if (st == nullptr) {
            return {ActionCode::NoStation, 0};
        }
        if (st->kind != StationKind::CuttingBoard) {
            return {ActionCode::InvalidItem, 0};
        }
        if (st->item.kind != ItemKind::Ingredient) {
            return {ActionCode::StationEmpty, 0};
        }
        if (st->item.ingredient.state != FoodState::Raw ||
            st->item.ingredient.type == FoodType::Potato) {
            return {ActionCode::InvalidItem, 0};
        }
        st->cutSteps = std::min(3, st->cutSteps + 1);
        if (st->cutSteps >= 3) {
            st->item.ingredient.state = FoodState::Chopped;
            return {ActionCode::CutReady, 0};
        }
        return {ActionCode::CutProgress, 0};
    }

    ActionResult handleInteract() {
        StationSnapshot* st = findStationAhead();
        if (st == nullptr) {
            return {ActionCode::NoStation, 0};
        }

        // 出餐口
        if (st->kind == StationKind::Serve) {
            return handleServe();
        }
        // 垃圾桶
        if (st->kind == StationKind::Trash) {
            if (heldItem_.kind == ItemKind::None) {
                return {ActionCode::EmptyHands, 0};
            }
            heldItem_ = emptyItem();
            return {ActionCode::Ok, 0};
        }
        // 取料箱与盘架
        if (st->kind == StationKind::TomatoBox ||
            st->kind == StationKind::LettuceBox ||
            st->kind == StationKind::PotatoBox ||
            st->kind == StationKind::PlateRack) {
            if (heldItem_.kind != ItemKind::None) {
                return {ActionCode::HandsFull, 0};
            }
            if (st->kind == StationKind::PlateRack) {
                heldItem_ = emptyItem();
                heldItem_.kind = ItemKind::Plate;
            } else {
                heldItem_ = emptyItem();
                heldItem_.kind = ItemKind::Ingredient;
                heldItem_.ingredient.state = FoodState::Raw;
                heldItem_.ingredient.type =
                    (st->kind == StationKind::TomatoBox) ? FoodType::Tomato :
                    (st->kind == StationKind::LettuceBox) ? FoodType::Lettuce :
                                                            FoodType::Potato;
            }
            return {ActionCode::Ok, 0};
        }

        // 装盘台 / 台面：支持手拿食材装入台面盘子，或手拿盘子装走台面食材
        if (st->kind == StationKind::PlatingTable || st->kind == StationKind::Counter) {
            if (heldItem_.kind == ItemKind::Ingredient &&
                st->item.kind == ItemKind::Plate) {
                st->item.plate.ingredients.push_back(heldItem_.ingredient);
                heldItem_ = emptyItem();
                return {ActionCode::Ok, 0};
            }
            if (heldItem_.kind == ItemKind::Plate &&
                st->item.kind == ItemKind::Ingredient) {
                heldItem_.plate.ingredients.push_back(st->item.ingredient);
                st->item = emptyItem();
                return {ActionCode::Ok, 0};
            }
        }

        // 炉子：允许放已切番茄或生土豆；加热中不能取出
        if (st->kind == StationKind::Stove) {
            if (heldItem_.kind == ItemKind::None) {
                if (st->item.kind == ItemKind::None) {
                    return {ActionCode::StationEmpty, 0};
                }
                if (st->heatPhase == HeatPhase::Heating) {
                    return {ActionCode::HeatingInProgress, 0};
                }
                heldItem_ = st->item;
                st->item = emptyItem();
                st->heatPhase = HeatPhase::None;
                st->heatElapsedSec = 0.0;
                return {ActionCode::Ok, 0};
            }
            if (st->item.kind != ItemKind::None) {
                // 允许端盘直接盛走已熟食材
                if (heldItem_.kind == ItemKind::Plate &&
                    st->item.kind == ItemKind::Ingredient &&
                    st->heatPhase != HeatPhase::Heating) {
                    heldItem_.plate.ingredients.push_back(st->item.ingredient);
                    st->item = emptyItem();
                    st->heatPhase = HeatPhase::None;
                    st->heatElapsedSec = 0.0;
                    return {ActionCode::Ok, 0};
                }
                return {ActionCode::StationOccupied, 0};
            }
            if (heldItem_.kind != ItemKind::Ingredient) {
                return {ActionCode::InvalidItem, 0};
            }
            const auto& ing = heldItem_.ingredient;
            const bool canCook =
                (ing.type == FoodType::Tomato && ing.state == FoodState::Chopped) ||
                (ing.type == FoodType::Potato && ing.state == FoodState::Raw);
            if (!canCook) {
                return {ActionCode::InvalidItem, 0};
            }
            st->item = heldItem_;
            heldItem_ = emptyItem();
            st->heatPhase = HeatPhase::Heating;
            st->heatElapsedSec = 0.0;
            return {ActionCode::Ok, 0};
        }

        // 通用取放（切配台、台面、装盘台）
        if (heldItem_.kind == ItemKind::None) {
            if (st->item.kind == ItemKind::None) {
                return {ActionCode::StationEmpty, 0};
            }
            heldItem_ = st->item;
            st->item = emptyItem();
            st->cutSteps = 0;
            return {ActionCode::Ok, 0};
        }
        if (st->item.kind != ItemKind::None) {
            return {ActionCode::StationOccupied, 0};
        }
        st->item = heldItem_;
        heldItem_ = emptyItem();
        st->cutSteps = 0;
        return {ActionCode::Ok, 0};
    }

    ActionResult handleServe() {
        if (heldItem_.kind != ItemKind::Plate) {
            return {ActionCode::NeedPlate, 0};
        }
        const auto& ings = heldItem_.plate.ingredients;
        for (const auto& ing : ings) {
            if (ing.state == FoodState::Burnt) {
                return {ActionCode::BurntDish, 0};
            }
        }

        DishId matchedDish = DishId::TomatoSoup;
        int pts = 0;
        if (ings.size() == 1 && ings[0].type == FoodType::Tomato &&
            ings[0].state == FoodState::Cooked) {
            matchedDish = DishId::TomatoSoup;
            pts = 40;
        } else if (ings.size() == 1 && ings[0].type == FoodType::Potato &&
                   ings[0].state == FoodState::Cooked) {
            matchedDish = DishId::BakedPotato;
            pts = 30;
        } else if (ings.size() == 2) {
            const bool a = (ings[0].type == FoodType::Tomato && ings[0].state == FoodState::Chopped &&
                            ings[1].type == FoodType::Lettuce && ings[1].state == FoodState::Chopped);
            const bool b = (ings[1].type == FoodType::Tomato && ings[1].state == FoodState::Chopped &&
                            ings[0].type == FoodType::Lettuce && ings[0].state == FoodState::Chopped);
            if (a || b) {
                matchedDish = DishId::Salad;
                pts = 20;
            } else {
                return {ActionCode::WrongRecipe, 0};
            }
        } else {
            return {ActionCode::WrongRecipe, 0};
        }

        for (auto it = orders_.begin(); it != orders_.end(); ++it) {
            if (it->dish == matchedDish && it->remainingSec > 0.0) {
                orders_.erase(it);
                heldItem_ = emptyItem();
                score_ += pts;
                return {ActionCode::Delivered, pts};
            }
        }
        return {ActionCode::NoActiveOrder, 0};
    }

    int levelId_ = 0;
    KitchenLayout layout_{};
    GridPos playerPos_{0, 0};
    Direction facing_ = Direction::Up;
    ItemSnapshot heldItem_{};
    std::vector<StationSnapshot> stations_;
    std::vector<OrderSnapshot> orders_;
    double durationSec_ = 120.0;
    double elapsedSec_ = 0.0;
    double remainingSec_ = 120.0;
    int score_ = 0;
    int targetScore_ = 80;
    GamePhase phase_ = GamePhase::NotStarted;
    bool passed_ = false;
};

#endif // KITCHEN_USE_REAL_SESSION

std::unique_ptr<ISessionBridge> createSessionBridge() {
#if KITCHEN_USE_REAL_SESSION
    return std::unique_ptr<ISessionBridge>(new RealSessionBridge());
#else
    return std::unique_ptr<ISessionBridge>(new MockSessionBridge());
#endif
}

cocos2d::Color4F stationColor(StationKind kind) {
    switch (kind) {
        case StationKind::TomatoBox:    return cocos2d::Color4F(0.76f, 0.24f, 0.22f, 1.0f);
        case StationKind::LettuceBox:   return cocos2d::Color4F(0.24f, 0.62f, 0.30f, 1.0f);
        case StationKind::PotatoBox:    return cocos2d::Color4F(0.66f, 0.50f, 0.26f, 1.0f);
        case StationKind::PlateRack:    return cocos2d::Color4F(0.76f, 0.79f, 0.84f, 1.0f);
        case StationKind::CuttingBoard: return cocos2d::Color4F(0.78f, 0.64f, 0.42f, 1.0f);
        case StationKind::Stove:        return cocos2d::Color4F(0.42f, 0.26f, 0.24f, 1.0f);
        case StationKind::PlatingTable: return cocos2d::Color4F(0.32f, 0.50f, 0.68f, 1.0f);
        case StationKind::Counter:      return cocos2d::Color4F(0.50f, 0.52f, 0.56f, 1.0f);
        case StationKind::Serve:        return cocos2d::Color4F(0.85f, 0.66f, 0.18f, 1.0f);
        case StationKind::Trash:        return cocos2d::Color4F(0.25f, 0.27f, 0.30f, 1.0f);
        case StationKind::BeefBox:      return cocos2d::Color4F(0.58f, 0.16f, 0.24f, 1.0f);
        default:                        return cocos2d::Color4F(0.20f, 0.20f, 0.20f, 1.0f);
    }
}

std::string stationShortName(StationKind kind) {
    switch (kind) {
        case StationKind::TomatoBox:    return "番茄";
        case StationKind::LettuceBox:   return "生菜";
        case StationKind::PotatoBox:    return "土豆";
        case StationKind::PlateRack:    return "盘架";
        case StationKind::CuttingBoard: return "切菜";
        case StationKind::Stove:        return "灶台";
        case StationKind::PlatingTable: return "装盘";
        case StationKind::Counter:      return "台面";
        case StationKind::Serve:        return "出餐";
        case StationKind::Trash:        return "垃圾";
        case StationKind::BeefBox:      return "牛肉";
        default:                        return "";
    }
}

cocos2d::Color4F ingredientColor(const Ingredient& ing) {
    if (ing.state == FoodState::Burnt) {
        return cocos2d::Color4F(0.12f, 0.10f, 0.10f, 1.0f);
    }
    if (ing.state == FoodState::Cooked) {
        return cocos2d::Color4F(0.95f, 0.62f, 0.16f, 1.0f);
    }
    switch (ing.type) {
        case FoodType::Tomato:  return cocos2d::Color4F(0.95f, 0.25f, 0.22f, 1.0f);
        case FoodType::Lettuce: return cocos2d::Color4F(0.35f, 0.85f, 0.40f, 1.0f);
        case FoodType::Potato:  return cocos2d::Color4F(0.84f, 0.69f, 0.42f, 1.0f);
        case FoodType::Beef:    return cocos2d::Color4F(0.68f, 0.18f, 0.24f, 1.0f);
        default:                return cocos2d::Color4F::WHITE;
    }
}

} // namespace

GameScene* GameScene::create(int levelId) {
    auto* scene = new (std::nothrow) GameScene();
    if (scene != nullptr && scene->initWithLevel(levelId)) {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool GameScene::initWithLevel(int levelId) {
    if (!cocos2d::Scene::init()) {
        return false;
    }

    session_ = createSessionBridge();
    if (!session_->startLevel(levelId)) {
        return false;
    }

    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
    const float scale = std::max(0.7f, visibleSize.height / 640.0f);

    // 深色背景底板
    auto* bg = cocos2d::LayerColor::create(cocos2d::Color4B(24, 28, 36, 255));
    addChild(bg, 0);

    staticMapNode_ = cocos2d::DrawNode::create();
    addChild(staticMapNode_, 10);

    stationLabelsNode_ = cocos2d::Node::create();
    addChild(stationLabelsNode_, 15);

    dynamicNode_ = cocos2d::DrawNode::create();
    addChild(dynamicNode_, 20);

    dynamicLabelsNode_ = cocos2d::Node::create();
    addChild(dynamicLabelsNode_, 25);

    // 左下角手持物提示与右下角快捷键提示
    const float tipFont = std::max(11.0f, 15.0f * scale);
    heldItemLabel_ = cocos2d::Label::createWithSystemFont("手持: 空", kUiFont, tipFont);
    heldItemLabel_->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
    heldItemLabel_->setPosition(cocos2d::Vec2(origin.x + 14.0f * scale, origin.y + 18.0f * scale));
    heldItemLabel_->setColor(cocos2d::Color3B(230, 240, 255));
    addChild(heldItemLabel_, 90);

    controlHintLabel_ = cocos2d::Label::createWithSystemFont(
        "WASD移动 | E交互/出餐 | 空格切菜 | Esc暂停", kUiFont, tipFont * 0.88f);
    controlHintLabel_->setAnchorPoint(cocos2d::Vec2(1.0f, 0.5f));
    controlHintLabel_->setPosition(
        cocos2d::Vec2(origin.x + visibleSize.width - 14.0f * scale, origin.y + 18.0f * scale));
    controlHintLabel_->setColor(cocos2d::Color3B(165, 178, 198));
    addChild(controlHintLabel_, 90);

    hud_.attachTo(*this);
    setupOverlays();
    setupKeyboardInput();

    const GameSnapshot initial = session_->snapshot();
    rebuildStaticMap(initial.layout);
    renderedLevelId_ = initial.levelId;
    render(initial);

    scheduleUpdate();
    return true;
}

void GameScene::onExit() {
    input_.reset();
    cocos2d::Scene::onExit();
}

void GameScene::setupKeyboardInput() {
    auto* listener = cocos2d::EventListenerKeyboard::create();
    listener->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key,
                                    cocos2d::Event* /*event*/) {
        if (session_ == nullptr) {
            return;
        }
        const GamePhase phase = session_->snapshot().phase;
        GameCommand cmd = GameCommand::Interact;
        if (input_.onKeyPressed(key, phase, cmd)) {
            dispatchInput(cmd);
        }
    };
    listener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key,
                                     cocos2d::Event* /*event*/) {
        input_.onKeyReleased(key);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}

void GameScene::setupOverlays() {
    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + visibleSize.width * 0.5f;
    const float centerY = origin.y + visibleSize.height * 0.5f;
    const float scale = std::max(0.7f, visibleSize.height / 640.0f);
    const float titleFont = std::max(20.0f, 34.0f * scale);
    const float btnFont = std::max(14.0f, 22.0f * scale);

    // 暂停浮层
    pauseLayer_ = cocos2d::LayerColor::create(cocos2d::Color4B(0, 0, 0, 170));
    pauseLayer_->setVisible(false);
    addChild(pauseLayer_, 200);

    auto* pauseTitle = cocos2d::Label::createWithSystemFont("游戏已暂停", kUiFont, titleFont);
    pauseTitle->setPosition(cocos2d::Vec2(centerX, centerY + 80.0f * scale));
    pauseLayer_->addChild(pauseTitle);

    auto* resumeItem = cocos2d::MenuItemLabel::create(
        cocos2d::Label::createWithSystemFont("继续游戏 (Esc)", kUiFont, btnFont),
        [this](cocos2d::Ref* /*sender*/) {
            dispatchInput(GameCommand::Resume);
        });
    auto* restartItem = cocos2d::MenuItemLabel::create(
        cocos2d::Label::createWithSystemFont("重新开始", kUiFont, btnFont),
        [this](cocos2d::Ref* /*sender*/) {
            input_.reset();
            dispatchInput(GameCommand::Restart);
        });
    auto* backItem = cocos2d::MenuItemLabel::create(
        cocos2d::Label::createWithSystemFont("返回选关", kUiFont, btnFont),
        [](cocos2d::Ref* /*sender*/) {
            cocos2d::Director::getInstance()->replaceScene(createLevelSelectScene());
        });

    auto* pauseMenu = cocos2d::Menu::create(resumeItem, restartItem, backItem, nullptr);
    pauseMenu->alignItemsVerticallyWithPadding(18.0f * scale);
    pauseMenu->setPosition(cocos2d::Vec2(centerX, centerY - 25.0f * scale));
    pauseLayer_->addChild(pauseMenu);

    // 结算浮层
    resultLayer_ = cocos2d::LayerColor::create(cocos2d::Color4B(0, 0, 0, 185));
    resultLayer_->setVisible(false);
    addChild(resultLayer_, 210);

    resultTitleLabel_ = cocos2d::Label::createWithSystemFont("关卡结束", kUiFont, titleFont);
    resultTitleLabel_->setPosition(cocos2d::Vec2(centerX, centerY + 95.0f * scale));
    resultLayer_->addChild(resultTitleLabel_);

    resultScoreLabel_ = cocos2d::Label::createWithSystemFont("", kUiFont, btnFont);
    resultScoreLabel_->setPosition(cocos2d::Vec2(centerX, centerY + 42.0f * scale));
    resultLayer_->addChild(resultScoreLabel_);

    auto* retryItem = cocos2d::MenuItemLabel::create(
        cocos2d::Label::createWithSystemFont("重新挑战", kUiFont, btnFont),
        [this](cocos2d::Ref* /*sender*/) {
            input_.reset();
            dispatchInput(GameCommand::Restart);
        });
    auto* exitItem = cocos2d::MenuItemLabel::create(
        cocos2d::Label::createWithSystemFont("返回选关", kUiFont, btnFont),
        [](cocos2d::Ref* /*sender*/) {
            cocos2d::Director::getInstance()->replaceScene(createLevelSelectScene());
        });

    auto* resultMenu = cocos2d::Menu::create(retryItem, exitItem, nullptr);
    resultMenu->alignItemsVerticallyWithPadding(18.0f * scale);
    resultMenu->setPosition(cocos2d::Vec2(centerX, centerY - 45.0f * scale));
    resultLayer_->addChild(resultMenu);
}

void GameScene::rebuildStaticMap(const KitchenLayout& layout) {
    staticMapNode_->clear();
    stationLabelsNode_->removeAllChildren();

    mapRows_ = static_cast<int>(layout.tiles.size());
    mapCols_ = mapRows_ > 0 ? static_cast<int>(layout.tiles[0].size()) : 0;
    if (mapRows_ <= 0 || mapCols_ <= 0) {
        return;
    }

    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();

    // 预留顶部 HUD（18%）与底部提示条（14%）
    const float hudHeight = std::max(58.0f, visibleSize.height * 0.17f);
    const float bottomReserve = std::max(38.0f, visibleSize.height * 0.13f);
    const float availWidth = visibleSize.width - 28.0f;
    const float availHeight = visibleSize.height - hudHeight - bottomReserve - 16.0f;

    tileSize_ = std::floor(std::min(
        availWidth / static_cast<float>(mapCols_),
        availHeight / static_cast<float>(mapRows_)));
    tileSize_ = std::max(18.0f, tileSize_);

    const float totalW = tileSize_ * static_cast<float>(mapCols_);
    const float totalH = tileSize_ * static_cast<float>(mapRows_);
    mapOriginX_ = origin.x + (visibleSize.width - totalW) * 0.5f;
    mapOriginY_ = origin.y + bottomReserve + (availHeight - totalH) * 0.5f;

    for (int r = 0; r < mapRows_; ++r) {
        for (int c = 0; c < mapCols_; ++c) {
            const cocos2d::Vec2 bl = gridToScreenBottomLeft({r, c});
            const cocos2d::Vec2 tr(bl.x + tileSize_, bl.y + tileSize_);
            const char ch = layout.tiles[r][c];

            if (ch == '#') {
                staticMapNode_->drawSolidRect(bl, tr, cocos2d::Color4F(0.24f, 0.27f, 0.34f, 1.0f));
                staticMapNode_->drawRect(bl, tr, cocos2d::Color4F(0.14f, 0.16f, 0.20f, 1.0f));
            } else {
                const bool checker = ((r + c) % 2 == 0);
                const cocos2d::Color4F floorCol =
                    checker ? cocos2d::Color4F(0.86f, 0.84f, 0.78f, 1.0f)
                            : cocos2d::Color4F(0.81f, 0.79f, 0.73f, 1.0f);
                staticMapNode_->drawSolidRect(bl, tr, floorCol);
                staticMapNode_->drawRect(bl, tr, cocos2d::Color4F(0.70f, 0.68f, 0.62f, 0.6f));
            }
        }
    }
}

void GameScene::dispatchInput(GameCommand command) {
    if (session_ == nullptr) {
        return;
    }
    const ActionResult result = session_->dispatch(command);
    showFeedback(result);
    render(session_->snapshot());
}

void GameScene::update(float dt) {
    if (session_ == nullptr) {
        return;
    }
    const std::vector<OrderExpired> expired = session_->update(dt);
    for (const auto& order : expired) {
        hud_.showExpired(order);
    }
    render(session_->snapshot());
}

void GameScene::render(const GameSnapshot& state) {
    if (state.levelId != renderedLevelId_ ||
        static_cast<int>(state.layout.tiles.size()) != mapRows_) {
        rebuildStaticMap(state.layout);
        renderedLevelId_ = state.levelId;
    }

    hud_.render(state);

    dynamicNode_->clear();
    dynamicLabelsNode_->removeAllChildren();

    const float tagFont = std::max(9.0f, tileSize_ * 0.22f);

    // 1. 绘制所有工位、占用物品、切配与加热进度条
    for (const auto& st : state.kitchen.stations) {
        const cocos2d::Vec2 bl = gridToScreenBottomLeft(st.pos);
        const cocos2d::Vec2 tr(bl.x + tileSize_, bl.y + tileSize_);
        const cocos2d::Vec2 pad(2.0f, 2.0f);

        dynamicNode_->drawSolidRect(bl + pad, tr - pad, stationColor(st.kind));
        dynamicNode_->drawRect(bl + pad, tr - pad, cocos2d::Color4F(0.10f, 0.10f, 0.12f, 0.9f));

        // 工位名称标签（顶部）
        auto* nameLbl = cocos2d::Label::createWithSystemFont(
            stationShortName(st.kind), kUiFont, tagFont);
        nameLbl->setPosition(cocos2d::Vec2(bl.x + tileSize_ * 0.5f, tr.y - tileSize_ * 0.18f));
        nameLbl->setColor(cocos2d::Color3B::WHITE);
        dynamicLabelsNode_->addChild(nameLbl);

        // 工位上的物品
        if (st.item.kind != ItemKind::None) {
            const cocos2d::Vec2 itemCenter(bl.x + tileSize_ * 0.5f, bl.y + tileSize_ * 0.48f);
            drawItemVisual(dynamicNode_, st.item, itemCenter, tileSize_ * 0.22f);

            std::string stationItemText = describeItem(st.item);
            if (st.item.kind == ItemKind::Plate && st.item.plate.ingredients.size() >= 2) {
                stationItemText = "盘(" + std::to_string(st.item.plate.ingredients.size()) + "料)";
            }
            auto* itemLbl = cocos2d::Label::createWithSystemFont(
                stationItemText, kUiFont, std::max(8.0f, tagFont * 0.82f));
            itemLbl->setPosition(cocos2d::Vec2(bl.x + tileSize_ * 0.5f, bl.y + tileSize_ * 0.24f));
            itemLbl->setColor(cocos2d::Color3B(255, 250, 220));
            dynamicLabelsNode_->addChild(itemLbl);
        }

        // 切配进度条（0~3）
        if (st.kind == StationKind::CuttingBoard && st.cutSteps > 0) {
            const float ratio = std::min(1.0f, static_cast<float>(st.cutSteps) / 3.0f);
            const float barY = bl.y + 4.0f;
            const float barH = std::max(4.0f, tileSize_ * 0.10f);
            dynamicNode_->drawSolidRect(
                cocos2d::Vec2(bl.x + 4.0f, barY),
                cocos2d::Vec2(tr.x - 4.0f, barY + barH),
                cocos2d::Color4F(0.15f, 0.15f, 0.15f, 0.9f));
            dynamicNode_->drawSolidRect(
                cocos2d::Vec2(bl.x + 4.0f, barY),
                cocos2d::Vec2(bl.x + 4.0f + (tileSize_ - 8.0f) * ratio, barY + barH),
                cocos2d::Color4F(0.30f, 0.85f, 0.95f, 1.0f));
        }

        // 灶台加热/完成/烧焦进度条
        if (st.kind == StationKind::Stove && st.heatPhase != HeatPhase::None) {
            const float barY = bl.y + 4.0f;
            const float barH = std::max(4.0f, tileSize_ * 0.11f);
            float ratio = 1.0f;
            cocos2d::Color4F fill(0.98f, 0.62f, 0.15f, 1.0f);
            if (st.heatPhase == HeatPhase::Heating) {
                ratio = static_cast<float>(std::min(1.0, st.heatElapsedSec / kUiStoveReadySec));
            } else if (st.heatPhase == HeatPhase::Ready) {
                ratio = static_cast<float>(std::min(
                    1.0, (st.heatElapsedSec - kUiStoveReadySec) / (kUiStoveBurntSec - kUiStoveReadySec)));
                fill = cocos2d::Color4F(0.25f, 0.92f, 0.35f, 1.0f);
            } else if (st.heatPhase == HeatPhase::Burnt) {
                ratio = 1.0f;
                fill = cocos2d::Color4F(0.85f, 0.12f, 0.12f, 1.0f);
            }
            dynamicNode_->drawSolidRect(
                cocos2d::Vec2(bl.x + 4.0f, barY),
                cocos2d::Vec2(tr.x - 4.0f, barY + barH),
                cocos2d::Color4F(0.12f, 0.12f, 0.12f, 0.95f));
            dynamicNode_->drawSolidRect(
                cocos2d::Vec2(bl.x + 4.0f, barY),
                cocos2d::Vec2(bl.x + 4.0f + (tileSize_ - 8.0f) * ratio, barY + barH),
                fill);
        }
    }

    // 2. 绘制玩家、朝向指示器与手持物品
    const cocos2d::Vec2 playerBl = gridToScreenBottomLeft(state.kitchen.playerPos);
    const cocos2d::Vec2 playerCenter(playerBl.x + tileSize_ * 0.5f,
                                     playerBl.y + tileSize_ * 0.5f);
    const float bodyRadius = tileSize_ * 0.34f;
    dynamicNode_->drawSolidCircle(playerCenter, bodyRadius, 0.0f, 24,
                                  cocos2d::Color4F(0.18f, 0.48f, 0.92f, 1.0f));
    dynamicNode_->drawCircle(playerCenter, bodyRadius, 0.0f, 24, false,
                             cocos2d::Color4F::WHITE);

    cocos2d::Vec2 dirVec(0.0f, 0.0f);
    switch (state.kitchen.facing) {
        case Direction::Up:    dirVec = cocos2d::Vec2(0.0f, 1.0f); break;
        case Direction::Down:  dirVec = cocos2d::Vec2(0.0f, -1.0f); break;
        case Direction::Left:  dirVec = cocos2d::Vec2(-1.0f, 0.0f); break;
        case Direction::Right: dirVec = cocos2d::Vec2(1.0f, 0.0f); break;
    }
    const cocos2d::Vec2 nosePos = playerCenter + dirVec * (bodyRadius * 0.85f);
    dynamicNode_->drawSolidCircle(nosePos, tileSize_ * 0.10f, 0.0f, 12,
                                  cocos2d::Color4F(1.0f, 0.90f, 0.25f, 1.0f));

    if (state.kitchen.heldItem.kind != ItemKind::None) {
        const cocos2d::Vec2 holdPos = playerCenter + dirVec * (bodyRadius * 0.45f);
        drawItemVisual(dynamicNode_, state.kitchen.heldItem, holdPos, tileSize_ * 0.18f);
    }
    heldItemLabel_->setString("手持: " + describeItem(state.kitchen.heldItem));

    // 3. 按 GamePhase 控制暂停与结算浮层
    pauseLayer_->setVisible(state.phase == GamePhase::Paused);
    resultLayer_->setVisible(state.phase == GamePhase::Finished);
    if (state.phase == GamePhase::Finished) {
        resultTitleLabel_->setString(state.passed ? "恭喜过关！" : "时间到，未达目标");
        resultTitleLabel_->setColor(state.passed ? cocos2d::Color3B(110, 235, 130)
                                                 : cocos2d::Color3B(255, 115, 115));
        resultScoreLabel_->setString("最终分数: " + std::to_string(state.score) +
                                     " / 目标分: " + std::to_string(state.targetScore));
    }
}

void GameScene::showFeedback(const ActionResult& result) {
    hud_.showFeedback(result);
}

cocos2d::Vec2 GameScene::gridToScreenBottomLeft(GridPos pos) const {
    // 地图坐标以左上角为 (0,0)、行向下增大；Cocos2d-x 以左下角为 (0,0)、Y 向上增大。
    const float x = mapOriginX_ + static_cast<float>(pos.col) * tileSize_;
    const float y = mapOriginY_ + static_cast<float>(mapRows_ - 1 - pos.row) * tileSize_;
    return cocos2d::Vec2(x, y);
}

void GameScene::drawItemVisual(cocos2d::DrawNode* canvas, const ItemSnapshot& item,
                               const cocos2d::Vec2& center, float radius) const {
    if (item.kind == ItemKind::Ingredient) {
        canvas->drawSolidCircle(center, radius, 0.0f, 16, ingredientColor(item.ingredient));
        if (item.ingredient.state == FoodState::Chopped) {
            canvas->drawCircle(center, radius, 0.0f, 16, false, cocos2d::Color4F::WHITE);
        }
        return;
    }
    if (item.kind == ItemKind::Plate) {
        canvas->drawSolidCircle(center, radius * 1.15f, 0.0f, 20,
                                cocos2d::Color4F(0.96f, 0.96f, 0.98f, 1.0f));
        canvas->drawCircle(center, radius * 1.15f, 0.0f, 20, false,
                           cocos2d::Color4F(0.40f, 0.45f, 0.55f, 1.0f));
        const std::size_t count = item.plate.ingredients.size();
        const float dotRadius = (count >= 3) ? radius * 0.44f : radius * 0.55f;
        const float dotStep = (count >= 3) ? radius * 0.58f : radius * 0.70f;
        for (std::size_t i = 0; i < count; ++i) {
            const float offset = (count == 1)
                                     ? 0.0f
                                     : (static_cast<float>(i) - 0.5f * static_cast<float>(count - 1)) *
                                           dotStep;
            canvas->drawSolidCircle(
                cocos2d::Vec2(center.x + offset, center.y),
                dotRadius, 0.0f, 12, ingredientColor(item.plate.ingredients[i]));
        }
    }
}

std::string GameScene::describeItem(const ItemSnapshot& item) {
    if (item.kind == ItemKind::None) {
        return "空";
    }
    if (item.kind == ItemKind::Ingredient) {
        return HudView::foodName(item.ingredient.type) + "(" +
               HudView::foodStateName(item.ingredient.state) + ")";
    }
    if (item.plate.ingredients.empty()) {
        return "空盘";
    }
    return "盘[" + HudView::formatRecipe(item.plate.ingredients) + "]";
}

} // namespace kitchen
