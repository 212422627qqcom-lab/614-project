#pragma once

#include <unordered_set>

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

    // 查询指定按键当前是否处于按住状态（供调试或单元测试验证）。
    bool isKeyHeld(cocos2d::EventKeyboard::KeyCode key) const;

private:
    static bool mapKeyToCommand(cocos2d::EventKeyboard::KeyCode key,
                                GamePhase phase,
                                GameCommand& outCommand);

    // 使用整型键码存储当前按住的键，避免依赖非标准的 enum class std::hash，
    // 用于屏蔽操作系统长按时连续发送的重复 onKeyPressed 事件。
    std::unordered_set<int> pressedKeys_;
};

} // namespace kitchen
