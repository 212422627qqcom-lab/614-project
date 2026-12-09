#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// B 负责的菜谱查询与判定。配方、得分和订单卡所需的食材应来自同一份配置。
struct Recipe {
  std::vector<Ingredient> required;
  int point;
};
class RecipeBook {
public:
    // 精确匹配整盘食材。匹配成功时才写入 outDish。
    bool match(const Plate& plate, DishId& outDish) const;
    int points(DishId dish) const;
    std::vector<Ingredient> required(DishId dish) const;
};

} // namespace kitchen
