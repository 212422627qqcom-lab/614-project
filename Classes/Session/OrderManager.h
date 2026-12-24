#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

class RecipeBook;
constexpr int MaxActiveOders = 3;

class OrderManager {
private:
    // deadlineSec 是从开局起算的截止时刻，到达该时刻即失效。
    struct ActiveOrder {
        int id;
        DishId dish;
        double deadlineSec;
    };

    std::vector<OrderSpec> schedule_;
    std::vector<ActiveOrder> activeOrders_;
    // 每处理一条计划就前进，只有实际发单才分配新 ID。
    std::size_t nextSpecIndex_ = 0;
    int nextOrderId_ = 1;

public:
    void reset(const LevelConfig& level);
    std::vector<OrderExpired> update(double nowSec);
    // 返回最早发出的有效同菜订单 ID，找不到时返回 0。
    int findOldestActive(DishId dish, double nowSec) const;
    // 仅移除指定且仍有效的订单，重复完成返回 false。
    bool complete(int orderId, double nowSec);
    std::vector<OrderSnapshot> snapshot(double nowSec, const RecipeBook& recipes) const;
};

} // namespace kitchen
