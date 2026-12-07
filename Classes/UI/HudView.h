#pragma once

#include "../Common/KitchenTypes.h"

namespace cocos2d {
class Node;
}

namespace kitchen {

// C 的游戏内界面。读取快照和操作结果，在场景节点上更新画面。
class HudView {
public:
    void attachTo(cocos2d::Node& parent);
    void render(const GameSnapshot& state);
    void showFeedback(const ActionResult& result);
    void showExpired(const OrderExpired& order);
};

} // namespace kitchen
