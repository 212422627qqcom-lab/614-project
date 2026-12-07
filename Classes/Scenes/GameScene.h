#pragma once

#include "2d/CCScene.h"
#include "../Common/KitchenTypes.h"

namespace kitchen {

// C 的厨房画面。接收键盘事件，通过 GameSession 读写整局状态。
class GameScene : public cocos2d::Scene {
public:
    static GameScene* create(int levelId);
    void update(float dt) override;

private:
    bool initWithLevel(int levelId);
    void dispatchInput(GameCommand command);
    void render(const GameSnapshot& state);
    void showFeedback(const ActionResult& result);

    // TODO(C): 实现时为当前场景保存 GameSession、InputController 和 HudView。
    // 场景节点只记录显示所需的信息；订单、分数和游戏时间由 GameSession 维护。
};

} // namespace kitchen
