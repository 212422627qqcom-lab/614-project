#include "RuleCheck.h"
#include "Session/LevelLoader.h"

using namespace kitchen;

namespace {
void checkLevel(int id, int seconds, int target, DishId first) {
    LevelConfig level{};
    CHECK(loadLevel(id, level));
    CHECK(level.id == id);
    CHECK(level.durationSec == seconds);
    CHECK(level.targetScore == target);

    const auto& map = level.layout.tiles;
    const auto spawn = level.layout.spawn;
    CHECK(!map.empty());
    for (const auto& row : map) {
        CHECK(row.size() == map.front().size());
    }
    CHECK(map.at(spawn.row).at(spawn.col) == '.');

    // 即使玩家一单也不交，当前两关也不应因超过三单而丢失计划。
    const auto& plan = level.orderSchedule;
    CHECK(plan.size() == 5);
    CHECK(plan.front().spawnAtSec == 0);
    CHECK(plan.front().dish == first);
    double previous = 0;
    for (const auto& order : plan) {
        CHECK(order.spawnAtSec >= previous);
        CHECK(order.lifetimeSec > 0);
        CHECK(order.spawnAtSec + order.lifetimeSec <= seconds);
        previous = order.spawnAtSec;
        int active = 0;
        for (const auto& other : plan) {
            if (other.spawnAtSec <= previous && previous < other.spawnAtSec + other.lifetimeSec) {
                ++active;
            }
        }
        CHECK(active <= 3);
    }
}

void invalidLevel() {
    LevelConfig level{};
    CHECK(loadLevel(2, level));
    const auto original = level.layout.tiles;
    CHECK(!loadLevel(0, level));
    CHECK(!loadLevel(3, level));
    CHECK(level.id == 2);
    CHECK(level.layout.tiles == original);
    CHECK(level.orderSchedule.size() == 5);
}
} // namespace

int main() {
    RuleChecks tests;
    tests.run("Standard kitchen", [] { checkLevel(1, 180, 60, DishId::TomatoSoup); });
    tests.run("Split kitchen", [] { checkLevel(2, 150, 75, DishId::BakedPotato); });
    tests.run("Unknown level preserves output", invalidLevel);
    return tests.result();
}
