#include "OrderManager.h"
#include "RecipeBook.h"
namespace kitchen {
// TODO(B): 在 OrderManager.h 增加私有状态。
// 每张活动订单至少存 ID、菜名和截止时间。还需保存本关出单计划、下一条待处理
// 计划的位置，以及下一次发单使用的 ID。计分和玩家手持盘由 GameSession 协调。


// TODO(B): 实现 reset(level) 和 update(nowSec)。
// reset 读取关卡出单计划，清空活动订单，把计划位置归零、下一单 ID 设为 1。
// GameSession 开局时会调用 update(0.0)，让第 0 秒的订单立即出现。
// 每次 update 先移除 nowSec >= deadlineSec 的活动订单，并逐张返回一次超时通知。
// 再处理所有到了计划时间的订单。最多保留 3 张有效订单，满时跳过该次计划。
// 即使本帧跨过多个出单时间，也要推进计划位置，避免同一计划在下一帧重复发单。
// 建议用 spawnAtSec + lifetimeSec 算截止时间，让相同计划不受帧率影响；已过期的
// 计划无需发单。只有实际发出的订单才取得下一个递增 ID。
void OrderManager::reset(const kitchen::LevelConfig &level) {
  schedule_ = level.orderSchedule;
  activeOrders_ = {};
  nextSpecIndex_ = 0;
  nextOrderId_ = 1;

};

std::vector<OrderExpired> OrderManager::update(double nowSec) { 
    std::vector<OrderExpired> Expired{};

        //先判断有无过期
          for (auto it = activeOrders_.begin();it != activeOrders_.end();) {
            if (it->deadlineSec <= nowSec) {
              Expired.push_back(OrderExpired{it->id,it->dish});
              it = activeOrders_.erase(it);
            } else {
              it++;
            }

          }

          //再分发新订单
          while (nextSpecIndex_ < schedule_.size()) {
            const OrderSpec& m_order = schedule_[nextSpecIndex_];
            const double & deadline= m_order.spawnAtSec + m_order.lifetimeSec;

            if (m_order.spawnAtSec <= nowSec && nowSec < deadline) {
              nextSpecIndex_++;
              if (activeOrders_.size() < MaxActiveOders) {
                activeOrders_.push_back({nextOrderId_, m_order.dish,
                                                   m_order.lifetimeSec +
                                                       m_order.spawnAtSec});
                nextOrderId_++;
              }
            } else if(nowSec >= deadline) {

              nextSpecIndex_++;
              continue;
                
            
            } else {
              break;
            }
          }
            
    
    
    
    
    
        return Expired;



}
// TODO(B): 实现 findOldestActive(dish, nowSec) 和 complete(orderId, nowSec)。
// 查找只看菜名相同且 nowSec < deadlineSec 的订单，按最小 ID 选最早发出的那张。
// 查找不修改状态。complete 则按 ID 复查订单有效性，仅删除指定的一张并返回
// true。 找不到、已过期或重复完成同一个 ID 时返回 false。

int OrderManager::findOldestActive(DishId dish, double nowSec) const { 
    for (const ActiveOrder& current : activeOrders_) {
    if (current.dish == dish && current.deadlineSec > nowSec) {
            return current.id;
        }
    }
    return 0;
  
        
}

bool OrderManager::complete(int orderId, double nowSec) { 
    auto it = activeOrders_.begin();
  for (; it != activeOrders_.end();it++) {
      if (it->id == orderId && it ->deadlineSec > nowSec ) {
      it = activeOrders_.erase(it);

        return true;
      }
  
  }
  return false;
}

 std::vector<OrderSnapshot>
    OrderManager::snapshot // 当前订单要求的食材和加工状态，供订单卡显示。
    (double nowSec, const RecipeBook &recipes) const {
        std::vector<OrderSnapshot> DisplayBoard{};
   for (const ActiveOrder &order : activeOrders_) {
          if (order.deadlineSec > nowSec) {
       OrderSnapshot card{};
       card.dish = order.dish;
       card.id = order.id;
       card.remainingSec = order.deadlineSec - nowSec;
       card.required = recipes.required(order.dish);
       DisplayBoard.push_back(card);
          } else {
            continue;
          }


         

   }
   return DisplayBoard;
        
 
 
 
 }








} // namespace kitchen





// TODO(B): 实现 snapshot(nowSec, recipes)。
// 为每张有效订单填 ID、菜名、配方和剩余时间。配方从 RecipeBook::required 获取，
// 剩余秒数按截止时间减当前游戏时间计算。此方法只读，不发单也不移除订单。

// 首轮自验：两张番茄汤单同时有效时，交付一次只完成第一张；第二次使用第一张的
// ID 返回 false。nowSec 恰好等于截止时间时，拒绝完成；超时通知只出现一次。
