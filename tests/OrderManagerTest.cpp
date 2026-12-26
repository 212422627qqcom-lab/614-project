#include "RuleCheck.h"
#include "Session/OrderManager.h"
#include "Session/RecipeBook.h"

using namespace kitchen;

namespace {
const RecipeBook book;
const DishId salad = DishId::Salad;
const DishId steak = DishId::Steak;

void sameDish() {
    LevelConfig level{};
    level.orderSchedule = {{0, salad, 20}, {0, salad, 10}};
    OrderManager orders;
    orders.reset(level);
    CHECK(orders.snapshot(0, book).empty());
    orders.update(0);
    orders.update(0);
    const auto cards = orders.snapshot(3, book);
    CHECK(cards.size() == 2);
    CHECK(cards[0].remainingSec == 17 && cards[1].remainingSec == 7);
    CHECK(cards[0].required.size() == 2);
    // 后一单先到期，仍应优先完成先发出的那张。
    CHECK(orders.findOldestActive(salad, 3) == 1);
    CHECK(!orders.complete(99, 3));
    CHECK(orders.complete(1, 3));
    CHECK(!orders.complete(1, 3));
    CHECK(orders.findOldestActive(salad, 3) == 2);
    CHECK(orders.snapshot(3, book).size() == 1);
}

void deadline() {
    LevelConfig level{};
    level.orderSchedule = {{0, salad, 5}, {0, steak, 5}, {5, salad, 8}};
    OrderManager orders;
    orders.reset(level);
    orders.update(0);
    CHECK(orders.findOldestActive(steak, 4.99) == 2);
    // 即使本帧还没清理活动表，也不能交付或显示到期订单。
    CHECK(orders.findOldestActive(steak, 5) == 0);
    CHECK(orders.snapshot(5, book).empty());
    CHECK(!orders.complete(2, 5));
    const auto expired = orders.update(5);
    CHECK(expired.size() == 2);
    CHECK(expired[0].id == 1 && expired[1].id == 2);
    CHECK(orders.update(5).empty());
    CHECK(orders.findOldestActive(salad, 5) == 3);
}

void capacity() {
    LevelConfig level{};
    level.orderSchedule = {{0, salad, 5}, {0, salad, 20}, {0, salad, 20},
                           {1, steak, 20}, {5, DishId::BakedPotato, 10}};
    OrderManager orders;
    orders.reset(level);
    orders.update(0);
    orders.update(1);
    CHECK(orders.snapshot(1, book).size() == 3);
    CHECK(orders.findOldestActive(steak, 1) == 0);
    CHECK(orders.update(5).size() == 1);
    CHECK(orders.findOldestActive(steak, 5) == 0);
    CHECK(orders.findOldestActive(DishId::BakedPotato, 5) == 4);
}

void skippedFrames() {
    LevelConfig level{};
    level.orderSchedule = {{1, salad, 2}, {2, steak, 10}, {3, salad, 20}};
    OrderManager orders;
    orders.reset(level);
    CHECK(orders.update(7).empty());
    const auto cards = orders.snapshot(7, book);
    CHECK(cards.size() == 2);
    CHECK(cards[0].id == 1 && cards[0].dish == steak && cards[0].remainingSec == 5);
    CHECK(cards[1].id == 2 && cards[1].remainingSec == 16);
    CHECK(cards[0].required.size() == 1);
    CHECK(cards[0].required[0].type == FoodType::Beef);
    CHECK(cards[0].required[0].state == FoodState::Cooked);
}

void resetSchedule() {
    LevelConfig level{};
    level.orderSchedule = {{0, salad, 10}, {1, steak, 20}};
    OrderManager orders;
    orders.reset(level);
    orders.update(3);
    level.orderSchedule = {{0, steak, 10}};
    orders.reset(level);
    CHECK(orders.snapshot(0, book).empty());
    orders.update(0);
    CHECK(orders.findOldestActive(steak, 0) == 1);
    CHECK(orders.findOldestActive(salad, 0) == 0);
}
} // namespace

int main() {
    RuleChecks tests;
    tests.run("Same-time orders and duplicate completion", sameDish);
    tests.run("Exact deadline and one-time expiry", deadline);
    tests.run("Full slots skip plans without consuming IDs", capacity);
    tests.run("Frame jump keeps scheduled deadlines", skippedFrames);
    tests.run("Reset replaces orders and resets IDs", resetSchedule);
    return tests.result();
}
