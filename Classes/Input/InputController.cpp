#include "InputController.h"

namespace kitchen {

using KeyCode = cocos2d::EventKeyboard::KeyCode;

bool InputController::onKeyPressed(KeyCode key, GamePhase phase,
                                   GameCommand& outCommand) {
    const int keyId = static_cast<int>(key);

    // 已经处于按住状态时，直接忽略系统自动重复派发的按下事件，
    // 保证 E、空格、Esc 以及按格移动在单次按下期间只触发一次。
    if (!pressedKeys_.insert(keyId).second) {
        return false;
    }

    return mapKeyToCommand(key, phase, outCommand);
}

void InputController::onKeyReleased(KeyCode key) {
    pressedKeys_.erase(static_cast<int>(key));
}

void InputController::reset() {
    pressedKeys_.clear();
}

bool InputController::isKeyHeld(KeyCode key) const {
    return pressedKeys_.find(static_cast<int>(key)) != pressedKeys_.end();
}

bool InputController::mapKeyToCommand(KeyCode key, GamePhase phase,
                                      GameCommand& outCommand) {
    // Esc 根据当前游戏阶段决定发 Pause 还是 Resume；
    // 未开局或已结算阶段按 Esc 不产生命令。
    if (key == KeyCode::KEY_ESCAPE) {
        if (phase == GamePhase::Playing) {
            outCommand = GameCommand::Pause;
            return true;
        }
        if (phase == GamePhase::Paused) {
            outCommand = GameCommand::Resume;
            return true;
        }
        return false;
    }

    // 仅在 Playing 阶段才把移动、交互、切配按键翻译为游戏命令，
    // 避免暂停或结算画面中误触发厨房操作。
    if (phase != GamePhase::Playing) {
        return false;
    }

    switch (key) {
        case KeyCode::KEY_W:
        case KeyCode::KEY_CAPITAL_W:
        case KeyCode::KEY_UP_ARROW:
            outCommand = GameCommand::MoveUp;
            return true;
        case KeyCode::KEY_S:
        case KeyCode::KEY_CAPITAL_S:
        case KeyCode::KEY_DOWN_ARROW:
            outCommand = GameCommand::MoveDown;
            return true;
        case KeyCode::KEY_A:
        case KeyCode::KEY_CAPITAL_A:
        case KeyCode::KEY_LEFT_ARROW:
            outCommand = GameCommand::MoveLeft;
            return true;
        case KeyCode::KEY_D:
        case KeyCode::KEY_CAPITAL_D:
        case KeyCode::KEY_RIGHT_ARROW:
            outCommand = GameCommand::MoveRight;
            return true;
        case KeyCode::KEY_E:
        case KeyCode::KEY_CAPITAL_E:
            outCommand = GameCommand::Interact;
            return true;
        case KeyCode::KEY_SPACE:
            outCommand = GameCommand::Process;
            return true;
        default:
            return false;
    }
}

} // namespace kitchen
