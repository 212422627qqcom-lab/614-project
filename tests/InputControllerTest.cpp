#include <cstdlib>
#include <iostream>

#include "Input/InputController.h"

namespace {

using KeyCode = cocos2d::EventKeyboard::KeyCode;
using kitchen::GameCommand;
using kitchen::GamePhase;
using kitchen::InputController;

#define CHECK(cond)                                                               \
    do {                                                                          \
        if (!(cond)) {                                                            \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " (" #cond   \
                      << ")" << std::endl;                                        \
            std::exit(1);                                                         \
        }                                                                         \
    } while (false)

void testMovementMapping() {
    InputController input;
    GameCommand cmd = GameCommand::Interact;

    CHECK(input.onKeyPressed(KeyCode::KEY_W, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveUp);
    CHECK(input.isKeyHeld(KeyCode::KEY_W));

    CHECK(input.onKeyPressed(KeyCode::KEY_S, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveDown);

    CHECK(input.onKeyPressed(KeyCode::KEY_A, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveLeft);

    CHECK(input.onKeyPressed(KeyCode::KEY_D, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveRight);

    // 方向键与大写锁定（CapsLock）状态下的字母键同样支持
    CHECK(input.onKeyPressed(KeyCode::KEY_UP_ARROW, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveUp);
    CHECK(input.onKeyPressed(KeyCode::KEY_DOWN_ARROW, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveDown);
    CHECK(input.onKeyPressed(KeyCode::KEY_LEFT_ARROW, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveLeft);
    CHECK(input.onKeyPressed(KeyCode::KEY_RIGHT_ARROW, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveRight);
    CHECK(input.onKeyPressed(KeyCode::KEY_CAPITAL_W, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::MoveUp);
}

void testSingleTriggerAntiRepeat() {
    InputController input;
    GameCommand cmd = GameCommand::MoveUp;

    // 长按 E 只触发一次
    CHECK(input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Interact);
    CHECK(!input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));
    CHECK(!input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));

    // 松开后可以再次触发
    input.onKeyReleased(KeyCode::KEY_E);
    CHECK(!input.isKeyHeld(KeyCode::KEY_E));
    CHECK(input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Interact);

    // 长按空格只触发一次
    CHECK(input.onKeyPressed(KeyCode::KEY_SPACE, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Process);
    CHECK(!input.onKeyPressed(KeyCode::KEY_SPACE, GamePhase::Playing, cmd));
    input.onKeyReleased(KeyCode::KEY_SPACE);
    CHECK(input.onKeyPressed(KeyCode::KEY_SPACE, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Process);
}

void testPhaseAndEscapeHandling() {
    InputController input;
    GameCommand cmd = GameCommand::Interact;

    // Playing -> Esc 触发 Pause，且长按不重复
    CHECK(input.onKeyPressed(KeyCode::KEY_ESCAPE, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Pause);
    CHECK(!input.onKeyPressed(KeyCode::KEY_ESCAPE, GamePhase::Playing, cmd));
    input.onKeyReleased(KeyCode::KEY_ESCAPE);

    // Paused 阶段按移动/交互/切配都应被屏蔽
    CHECK(!input.onKeyPressed(KeyCode::KEY_W, GamePhase::Paused, cmd));
    CHECK(!input.onKeyPressed(KeyCode::KEY_E, GamePhase::Paused, cmd));
    CHECK(!input.onKeyPressed(KeyCode::KEY_SPACE, GamePhase::Paused, cmd));

    // Paused -> Esc 触发 Resume
    CHECK(input.onKeyPressed(KeyCode::KEY_ESCAPE, GamePhase::Paused, cmd));
    CHECK(cmd == GameCommand::Resume);
    input.onKeyReleased(KeyCode::KEY_ESCAPE);

    // Finished / NotStarted 阶段按 Esc 和操作键均不触发
    CHECK(!input.onKeyPressed(KeyCode::KEY_ESCAPE, GamePhase::Finished, cmd));
    input.onKeyReleased(KeyCode::KEY_ESCAPE);
    CHECK(!input.onKeyPressed(KeyCode::KEY_ESCAPE, GamePhase::NotStarted, cmd));
}

void testResetClearsStuckKeys() {
    InputController input;
    GameCommand cmd = GameCommand::MoveUp;

    CHECK(input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));
    CHECK(input.isKeyHeld(KeyCode::KEY_E));

    // 模拟切场景或窗口失焦时未收到 onKeyReleased，通过 reset() 解除卡键
    input.reset();
    CHECK(!input.isKeyHeld(KeyCode::KEY_E));
    CHECK(input.onKeyPressed(KeyCode::KEY_E, GamePhase::Playing, cmd));
    CHECK(cmd == GameCommand::Interact);
}

void testUnmappedKeyIgnored() {
    InputController input;
    GameCommand cmd = GameCommand::MoveUp;
    CHECK(!input.onKeyPressed(KeyCode::KEY_Q, GamePhase::Playing, cmd));
    CHECK(!input.onKeyPressed(KeyCode::KEY_NONE, GamePhase::Playing, cmd));
}

} // namespace

int main() {
    testMovementMapping();
    testSingleTriggerAntiRepeat();
    testPhaseAndEscapeHandling();
    testResetClearsStuckKeys();
    testUnmappedKeyIgnored();

    std::cout << "[PASS] All InputController unit tests passed (5/5)." << std::endl;
    return 0;
}
