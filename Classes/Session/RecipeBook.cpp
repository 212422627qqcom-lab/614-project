#include "RecipeBook.h"
#include <map>
#include <algorithm>
#include <utility>
#include <stdexcept>
#include <iostream>
using namespace kitchen;


// 配方约定：
//   TomatoSoup   = Tomato + Cooked，1 份，40 分。
//   Salad        = Tomato + Chopped 和 Lettuce + Chopped，各 1 份，20 分。
//   BakedPotato  = Potato + Cooked，1 份，30 分。
// 用同一份配方配置回答 match、points 和 required，避免界面显示的配方与实际判定不同。
std::map<DishId, Recipe> recipes = {
    {DishId::TomatoSoup, Recipe{{{FoodType::Tomato, FoodState::Cooked}}, 40}},
    {DishId::Salad, Recipe{{{FoodType::Tomato, FoodState::Chopped},
                            {FoodType::Lettuce, FoodState::Chopped}},
                           20}},
    {DishId::BakedPotato, Recipe{{{FoodType::Potato, FoodState::Cooked}}, 30}},
    {DishId::Steak, Recipe{{{FoodType::Beef, FoodState::Cooked}}, 45}},
    {DishId::TomatoPotatoBeefStew,
     Recipe{{{FoodType::Tomato, FoodState::Cooked},
             {FoodType::Potato, FoodState::Cooked},
             {FoodType::Beef, FoodState::Cooked}}, 80}}
};



// TODO(B): 实现 RecipeBook::match。
// 先比较整盘食材总数，再按“食材种类 + 加工状态”核对各自出现的次数。
// 例如切番茄和切生菜先放哪个都能匹配；两份切番茄不能顶替一份切生菜。
// 空盘、缺料、多料、状态不符和烧焦食材都不能匹配。成功时写 outDish，再返回 true。
// 判定只读餐盘。提示“已烧焦”以及是否收盘，由 GameSession 在交付时处理。
using IngredientKey = std::pair<FoodType,FoodState>;
using IngredientCounts = std::map<IngredientKey, int>;//计数

IngredientCounts CountProcess(const std::vector<Ingredient>& plate) {
  IngredientCounts count;
  for (Ingredient process : plate) {

    ++count[{process.type, process.state}];
  }
  return count;
}


bool RecipeBook::match(const Plate &plate, DishId &outDish) const {
    //判断数量是否相符
  bool if_counts_equal = false;
  for (const auto &entry : recipes) {
    if (entry.second.required.size() == plate.ingredients.size()) {
      if_counts_equal = true;
    }
  }
   
  if (if_counts_equal == false) {
      return 0;
  
  }

  IngredientCounts count_plate_process = CountProcess(plate.ingredients);
  for (const auto &entry : recipes) {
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
    
  
  } catch (const std::invalid_argument &e) {
    std::cerr << e.what() << '\n';
    return {};

  }
  return it->second.required;

}
// TODO(B): 实现 RecipeBook::points / RecipeBook::required。
// points 按已明确的菜名返回基础分；required 返回配方中的食材副本，供订单卡显示。
// 这两个查询不发单、不计分，也不依赖界面或游戏时间。
int RecipeBook::points(DishId dish) const{
  auto it = recipes.find(dish);
  try {

    if (it == recipes.end()) {
      throw std::invalid_argument("无效菜品");
    }

  } catch (const std::invalid_argument &e) {
    std::cerr << e.what() << '\n';
    return {};
  }
  return it->second.point;

}
    // 首轮自验：煮番茄单份匹配 TomatoSoup 且基础分是 40；生番茄、烧焦番茄和双份
// 煮番茄都不能匹配。补齐沙拉后，交换两份食材的装盘顺序，结果应一致。
