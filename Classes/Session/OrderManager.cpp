#include "OrderManager.h"
#include "RecipeBook.h"

namespace kitchen {

void OrderManager::reset(const kitchen::LevelConfig& level) {
    schedule_ = level.orderSchedule;
    activeOrders_ = {};
    nextSpecIndex_ = 0;
    nextOrderId_ = 1;
};

std::vector<OrderExpired> OrderManager::update(double nowSec) {
    std::vector<OrderExpired> Expired{};
    // 先清理到期订单，为同一时刻的新单腾出位置。erase 返回下一个有效迭代器。
    for (auto it = activeOrders_.begin(); it != activeOrders_.end();) {
        if (it->deadlineSec <= nowSec) {
            Expired.push_back(OrderExpired{it->id, it->dish});
            it = activeOrders_.erase(it);
        } else {
            it++;
        }
    }

    // 一帧可跨过多条计划。按计划时刻计算截止时间，满单时跳过，不在下一帧补发。
    while (nextSpecIndex_ < schedule_.size()) {
        const OrderSpec& m_order = schedule_[nextSpecIndex_];
        const double& deadline = m_order.spawnAtSec + m_order.lifetimeSec;
        if (m_order.spawnAtSec <= nowSec && nowSec < deadline) {
            nextSpecIndex_++;
            if (activeOrders_.size() < MaxActiveOders) {
                activeOrders_.push_back(
                    {nextOrderId_, m_order.dish, m_order.lifetimeSec + m_order.spawnAtSec});
                nextOrderId_++;
            }
        } else if (nowSec >= deadline) {
            nextSpecIndex_++;
            continue;
        } else {
            break;
        }
    }
    return Expired;
}

int OrderManager::findOldestActive(DishId dish, double nowSec) const {
    // 活动列表保持发单顺序，首个有效匹配就是最早的一单。
    for (const ActiveOrder& current : activeOrders_) {
        if (current.dish == dish && current.deadlineSec > nowSec) {
            return current.id;
        }
    }
    return 0;
}

bool OrderManager::complete(int orderId, double nowSec) {
    auto it = activeOrders_.begin();
    for (; it != activeOrders_.end(); it++) {
        if (it->id == orderId && it->deadlineSec > nowSec) {
            it = activeOrders_.erase(it);
            return true;
        }
    }
    return false;
}

std::vector<OrderSnapshot> OrderManager::snapshot(double nowSec, const RecipeBook& recipes) const {
    std::vector<OrderSnapshot> DisplayBoard{};
    for (const ActiveOrder& order : activeOrders_) {
        if (order.deadlineSec > nowSec) {
            OrderSnapshot card{};
            card.dish = order.dish;
            card.id = order.id;
            card.remainingSec = order.deadlineSec - nowSec;
            // 根据订单的菜品查配方，活动订单本身无需保存食材副本。
            card.required = recipes.required(order.dish);
            DisplayBoard.push_back(card);
        } else {
            continue;
        }
    }
    return DisplayBoard;
}

} // namespace kitchen
