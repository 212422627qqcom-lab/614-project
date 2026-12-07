#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

class RecipeBook;

// B 负责的订单生命周期。nowSec 是从本局开局起算的游戏时间，单位为秒。
class OrderManager {
public:
    void reset(const LevelConfig& level);
    std::vector<OrderExpired> update(double nowSec);

    // 查找编号最小的有效同菜订单；没找到时返回 0。
    int findOldestActive(DishId dish, double nowSec) const;
    bool complete(int orderId, double nowSec);

    std::vector<OrderSnapshot> snapshot(
        double nowSec, const RecipeBook& recipes) const;
};

} // namespace kitchen
