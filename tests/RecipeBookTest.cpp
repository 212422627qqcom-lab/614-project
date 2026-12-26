#include "RuleCheck.h"
#include "Session/RecipeBook.h"
#include <algorithm>

using namespace kitchen;

namespace {
const RecipeBook book;
const Ingredient tomato{FoodType::Tomato, FoodState::Cooked};
const Ingredient potato{FoodType::Potato, FoodState::Cooked};
const Ingredient beef{FoodType::Beef, FoodState::Cooked};
const Ingredient choppedTomato{FoodType::Tomato, FoodState::Chopped};
const Ingredient lettuce{FoodType::Lettuce, FoodState::Chopped};

void expectDish(const Plate& plate, DishId expected, int points) {
    DishId actual{};
    CHECK(book.match(plate, actual));
    CHECK(actual == expected);
    CHECK(book.points(expected) == points);
    CHECK(book.match(Plate{book.required(expected)}, actual));
    CHECK(actual == expected);
}

void singleIngredients() {
    expectDish({{tomato}}, DishId::TomatoSoup, 40);
    expectDish({{potato}}, DishId::BakedPotato, 30);
    expectDish({{beef}}, DishId::Steak, 45);
}

void saladOrder() {
    expectDish({{lettuce, choppedTomato}}, DishId::Salad, 20);
    expectDish({{choppedTomato, lettuce}}, DishId::Salad, 20);
}

void stewPermutations() {
    const Ingredient items[] = {beef, potato, tomato};
    int order[] = {0, 1, 2};
    do {
        expectDish({{items[order[0]], items[order[1]], items[order[2]]}},
                   DishId::TomatoPotatoBeefStew, 80);
    } while (std::next_permutation(order, order + 3));
}

void rejectInvalidPlates() {
    const Plate invalid[] = {
        {}, {{{FoodType::Beef, FoodState::Raw}}}, {{{FoodType::Beef, FoodState::Burnt}}},
        {{tomato, lettuce}}, {{choppedTomato, choppedTomato}}, {{beef, potato}},
        {{beef, potato, potato}}, {{beef, potato, tomato, tomato}}
    };
    for (const auto& plate : invalid) {
        DishId unchanged = DishId::Salad;
        CHECK(!book.match(plate, unchanged));
        CHECK(unchanged == DishId::Salad);
    }
}
} // namespace

int main() {
    RuleChecks tests;
    tests.run("Single ingredients and scores", singleIngredients);
    tests.run("Both salad orders", saladOrder);
    tests.run("All six stew permutations", stewPermutations);
    tests.run("Invalid plates leave output unchanged", rejectInvalidPlates);
    return tests.result();
}
