#include "RuleCheck.h"
#include "Session/GameSession.h"
#include <queue>
#include <set>
#include <utility>

using namespace kitchen;

namespace {
// 只通过公开命令操作玩家。按当前地图找路，最后朝工位移动一次完成转向。
void face(GameSession& game, char target) {
    const auto state = game.snapshot();
    const auto& tiles = state.layout.tiles;
    const auto start = state.kitchen.playerPos;
    const int width = static_cast<int>(tiles.at(0).size());
    const int height = static_cast<int>(tiles.size());
    struct Step {
        int dr, dc;
        GameCommand command;
    };
    const Step steps[] = {{-1, 0, GameCommand::MoveUp}, {1, 0, GameCommand::MoveDown},
                          {0, -1, GameCommand::MoveLeft}, {0, 1, GameCommand::MoveRight}};
    using Path = std::vector<GameCommand>;
    std::queue<std::pair<GridPos, Path>> pending;
    std::set<int> visited;
    pending.push({start, {}});
    while (!pending.empty()) {
        const auto current = pending.front();
        pending.pop();
        const auto pos = current.first;
        if (!visited.insert(pos.row * width + pos.col).second) {
            continue;
        }
        for (const auto& step : steps) {
            const GridPos next{pos.row + step.dr, pos.col + step.dc};
            if (next.row < 0 || next.col < 0 || next.row >= height || next.col >= width) {
                continue;
            }
            const char tile = tiles[next.row][next.col];
            if (tile == target) {
                for (auto move : current.second) {
                    CHECK(game.dispatch(move).code == ActionCode::Ok);
                }
                CHECK(game.dispatch(step.command).code == ActionCode::Blocked);
                return;
            }
            if (tile == '.') {
                auto path = current.second;
                path.push_back(step.command);
                pending.push({next, path});
            }
        }
    }
    throw std::runtime_error(std::string("Unreachable station: ") + target);
}

void interact(GameSession& game, char station, ActionCode expected = ActionCode::Ok) {
    face(game, station);
    CHECK(game.dispatch(GameCommand::Interact).code == expected);
}

void preparePlate(GameSession& game) {
    interact(game, 'B');
    interact(game, 'A');
}

void addIngredient(GameSession& game, char box, bool cut, bool heat) {
    interact(game, box);
    if (cut) {
        interact(game, 'C');
        CHECK(game.dispatch(GameCommand::Process).code == ActionCode::CutProgress);
        CHECK(game.dispatch(GameCommand::Process).code == ActionCode::CutProgress);
        CHECK(game.dispatch(GameCommand::Process).code == ActionCode::CutReady);
        interact(game, 'C');
    }
    if (heat) {
        interact(game, 'H');
        game.update(5);
        interact(game, 'H');
    }
    interact(game, 'A');
}

void deliver(GameSession& game, int points) {
    interact(game, 'A');
    face(game, 'S');
    const auto before = game.snapshot();
    const auto result = game.dispatch(GameCommand::Interact);
    CHECK(result.code == ActionCode::Delivered && result.scoreDelta == points);
    const auto after = game.snapshot();
    CHECK(after.score == before.score + points);
    CHECK(after.kitchen.heldItem.kind == ItemKind::None);
    CHECK(after.orders.size() + 1 == before.orders.size());
    CHECK(game.dispatch(GameCommand::Interact).code == ActionCode::NeedPlate);
    CHECK(game.snapshot().score == after.score);
}

void phases() {
    GameSession game{};
    CHECK(game.snapshot().phase == GamePhase::NotStarted);
    CHECK(!game.startLevel(99));
    CHECK(game.dispatch(GameCommand::Restart).code == ActionCode::InvalidPhase);
    CHECK(game.startLevel(1));
    CHECK(!game.startLevel(0));
    CHECK(game.snapshot().levelId == 1);
    CHECK(game.snapshot().orders.size() == 1);
    CHECK(game.update(180).size() == 1);
    const auto end = game.snapshot();
    CHECK(end.phase == GamePhase::Finished && !end.passed && end.remainingSec == 0);
    CHECK(game.dispatch(GameCommand::Interact).code == ActionCode::NotPlaying);
}

void pauseCooking() {
    GameSession game{};
    CHECK(game.startLevel(2));
    interact(game, 'M');
    interact(game, 'C', ActionCode::InvalidItem);
    interact(game, 'H');
    game.update(2);
    CHECK(game.dispatch(GameCommand::Pause).code == ActionCode::Ok);
    CHECK(game.dispatch(GameCommand::Pause).code == ActionCode::InvalidPhase);
    CHECK(game.dispatch(GameCommand::Process).code == ActionCode::NotPlaying);
    CHECK(game.dispatch(GameCommand::MoveLeft).code == ActionCode::NotPlaying);
    CHECK(game.update(100).empty());
    const auto paused = game.snapshot();
    CHECK(paused.remainingSec == 148);
    CHECK(paused.orders.size() == 1 && paused.orders[0].remainingSec == 63);
    CHECK(game.dispatch(GameCommand::Resume).code == ActionCode::Ok);
    CHECK(game.dispatch(GameCommand::Interact).code == ActionCode::HeatingInProgress);
    game.update(3);
    CHECK(game.dispatch(GameCommand::Interact).code == ActionCode::Ok);
    CHECK(game.snapshot().kitchen.heldItem.ingredient.state == FoodState::Cooked);
}

void failedDelivery() {
    GameSession game{};
    CHECK(game.startLevel(1));
    preparePlate(game);
    interact(game, 'A');
    interact(game, 'S', ActionCode::WrongRecipe);
    CHECK(game.snapshot().kitchen.heldItem.kind == ItemKind::Plate);
    interact(game, 'A');
    interact(game, 'P');
    interact(game, 'H');
    game.update(8);
    interact(game, 'H');
    interact(game, 'A');
    interact(game, 'A');
    interact(game, 'S', ActionCode::BurntDish);
    const auto failed = game.snapshot();
    CHECK(failed.score == 0 && failed.orders.size() == 1);
    CHECK(failed.kitchen.heldItem.kind == ItemKind::Plate);
    CHECK(failed.kitchen.heldItem.plate.ingredients.size() == 1);
    interact(game, 'X');
    CHECK(game.snapshot().kitchen.heldItem.kind == ItemKind::None);
}

void exactTarget() {
    GameSession game{};
    CHECK(game.startLevel(1));
    preparePlate(game);
    addIngredient(game, 'T', true, true);
    deliver(game, 40);
    preparePlate(game);
    addIngredient(game, 'L', true, false);
    addIngredient(game, 'T', true, false);
    interact(game, 'A');
    interact(game, 'S', ActionCode::NoActiveOrder);
    CHECK(game.snapshot().score == 40);
    game.update(50); // 第 55 秒沙拉订单出现，之前保留的餐盘可以再次提交。
    CHECK(game.dispatch(GameCommand::Interact).code == ActionCode::Delivered);
    CHECK(game.snapshot().score == 60 && game.snapshot().phase == GamePhase::Playing);
    game.update(125);
    CHECK(game.snapshot().passed && game.snapshot().phase == GamePhase::Finished);
    CHECK(game.dispatch(GameCommand::Restart).code == ActionCode::Ok);
    const auto reset = game.snapshot();
    CHECK(reset.score == 0 && !reset.passed && reset.remainingSec == 180);
    CHECK(reset.orders.size() == 1 && reset.orders[0].id == 1);
    CHECK(reset.kitchen.playerPos == reset.layout.spawn);
}

void splitKitchen() {
    GameSession game{};
    CHECK(game.startLevel(2));
    preparePlate(game);
    addIngredient(game, 'P', false, true);
    deliver(game, 30);
    preparePlate(game);
    addIngredient(game, 'M', false, true);
    deliver(game, 45);
    game.update(20);
    preparePlate(game);
    addIngredient(game, 'M', false, true);
    addIngredient(game, 'T', true, true);
    addIngredient(game, 'P', false, true);
    deliver(game, 80);
    game.update(105);
    CHECK(game.snapshot().score == 155 && game.snapshot().passed);
}
} // namespace

int main() {
    RuleChecks tests;
    tests.run("Startup, invalid levels and failed round", phases);
    tests.run("Pause freezes level, order and stove", pauseCooking);
    tests.run("Wrong and burnt dishes preserve plate and score", failedDelivery);
    tests.run("Early delivery, exact target and restart", exactTarget);
    tests.run("Potato, steak and stew in split kitchen", splitKitchen);
    return tests.result();
}
