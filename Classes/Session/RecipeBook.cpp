#include "RecipeBook.h"
#include <map>
#include <algorithm>
#include <utility>
#include <stdexcept>
#include <iostream>

using namespace kitchen;

std::map<DishId, Recipe> recipes = {
    {DishId::TomatoSoup, Recipe{{{FoodType::Tomato, FoodState::Cooked}}, 40}},
    {DishId::Salad,
     Recipe{{{FoodType::Tomato, FoodState::Chopped}, {FoodType::Lettuce, FoodState::Chopped}}, 20}},
    {DishId::BakedPotato, Recipe{{{FoodType::Potato, FoodState::Cooked}}, 30}},
    {DishId::Steak, Recipe{{{FoodType::Beef, FoodState::Cooked}}, 45}},
    {DishId::TomatoPotatoBeefStew, Recipe{{{FoodType::Tomato, FoodState::Cooked},
                                           {FoodType::Potato, FoodState::Cooked},
                                           {FoodType::Beef, FoodState::Cooked}},
                                          80}}
};

// 把种类和加工状态一起作为键。每个键分别计数，保留重复数量并忽略装盘顺序。
using IngredientKey = std::pair<FoodType, FoodState>;
using IngredientCounts = std::map<IngredientKey, int>;

IngredientCounts CountProcess(const std::vector<Ingredient>& plate) {
    IngredientCounts count;
    for (Ingredient process : plate) {
        ++count[{process.type, process.state}];
    }
    return count;
}

bool RecipeBook::match(const Plate& plate, DishId& outDish) const {
    // 先排除没有任何菜谱使用的食材总数，再比较计数表。
    bool if_counts_equal = false;
    for (const auto& entry : recipes) {
        if (entry.second.required.size() == plate.ingredients.size()) {
            if_counts_equal = true;
        }
    }

    if (if_counts_equal == false) {
        return 0;
    }

    IngredientCounts count_plate_process = CountProcess(plate.ingredients);
    for (const auto& entry : recipes) {
        IngredientCounts count_recipe_process = CountProcess(entry.second.required);
        if (count_plate_process == count_recipe_process) {
            outDish = entry.first;
            return true;
        }
    }
    return false;
};

std::vector<Ingredient> RecipeBook::required(DishId dish) const {
    auto it = recipes.find(dish);
    try {
        if (it == recipes.end()) {
            throw std::invalid_argument("无效菜品");
        }
    } catch (const std::invalid_argument& e) {
        std::cerr << e.what() << '\n';
        return {};
    }
    return it->second.required;
}

int RecipeBook::points(DishId dish) const {
    auto it = recipes.find(dish);
    try {
        if (it == recipes.end()) {
            throw std::invalid_argument("无效菜品");
        }
    } catch (const std::invalid_argument& e) {
        std::cerr << e.what() << '\n';
        return {};
    }
    return it->second.point;
}
