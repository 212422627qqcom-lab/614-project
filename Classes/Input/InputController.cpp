#include "InputController.h"

// TODO(C): 实现按键翻译。WASD 对应四个 Move 命令，也可一并支持方向键。
// E 发 Interact，空格发 Process。Esc 在 Playing 时发 Pause，在 Paused 时发 Resume。
// 界面不根据按键直接修改盘子、工位或订单，而是把命令交给 GameSession。

// TODO(C): 记录已经按住的键，松开时清掉记录。
// E、空格和 Esc 按下一次只发一条命令，排除系统长按重复事件。
// 第一版移动也可先按一下走一步；若后续要做长按连走，用独立的移动间隔。
// 离开场景或失去焦点时可调用 reset，避免回到窗口后出现卡键。

// 首轮自验：长按 E 或空格只触发一次。松开再按才触发第二次。
