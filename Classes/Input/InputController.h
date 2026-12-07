#pragma once

#include "base/CCEventKeyboard.h"
#include "../Common/KitchenTypes.h"

namespace kitchen {

// C 将 Cocos2d-x 的键盘事件翻译成共用命令。游戏状态通过参数传入。
class InputController {
public:
    // 有命令时返回 true 并填写 outCommand，未映射或被抑制的按键返回 false。
    bool onKeyPressed(cocos2d::EventKeyboard::KeyCode key, GamePhase phase,
                      GameCommand& outCommand);
    void onKeyReleased(cocos2d::EventKeyboard::KeyCode key);
    void reset();
};

} // namespace kitchen
