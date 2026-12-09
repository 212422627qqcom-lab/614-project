#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

class RecipeBook;
constexpr int MaxActiveOders = 3;//最大同时生效订单数

// B 负责的订单生命周期。nowSec 是从本局开局起算的游戏时间，单位为秒。
class OrderManager {
private:
  struct ActiveOrder {
    int id;
    DishId dish;
    double deadlineSec;
  };

  std::vector<OrderSpec> schedule_;       // 本关的出单计划
  std::vector<ActiveOrder> activeOrders_; // 已发出的订单
  std::size_t nextSpecIndex_ = 0;         // 下一条待处理的计划下标
  int nextOrderId_ = 1;                   // 下一张实际发出的订单编号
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
