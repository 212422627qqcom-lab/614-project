#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// 判菜、订单展示和计分共用同一份配方。
struct Recipe {
    std::vector<Ingredient> required;
    int point;
};

class RecipeBook {
public:
    // 精确匹配整盘食材，只有成功时才写入 outDish。
    bool match(const Plate& plate, DishId& outDish) const;
    int points(DishId dish) const;
    std::vector<Ingredient> required(DishId dish) const;
};

} // namespace kitchen
