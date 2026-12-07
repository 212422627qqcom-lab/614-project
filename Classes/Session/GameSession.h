#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// 一局游戏的规则入口。界面提交命令，GameSession 协调厨房、订单、计分和游戏时间。
class GameSession {
public:
    // 按关卡配置重置厨房、订单、分数和时钟。编号不存在时返回 false。
    bool startLevel(int levelId);
    // 移动和加工交给厨房处理。出餐口先判菜并匹配有效订单，成功后才收盘和加分。
    ActionResult dispatch(GameCommand command);
    // dtSec 是本帧经过的秒数。暂停时不推进游戏时间，返回值是本帧新超时的订单。
    std::vector<OrderExpired> update(float dtSec);
    // 把厨房、订单和分数等状态复制给界面，界面可用它刷新画面。
    GameSnapshot snapshot() const;
};

} // namespace kitchen
