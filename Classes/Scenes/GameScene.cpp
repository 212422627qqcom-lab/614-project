#include "GameScene.h"

// TODO(C): 实现 create(levelId) 和 initWithLevel(levelId)。
// 按 Cocos2d-x 场景创建规则初始化；用 B 的 startLevel(levelId) 开局，失败时返回选择页。
// 注册与当前场景绑定的键盘监听器，调用 InputController 获取命令，启用每帧 update。
// 首轮可以先用手写 GameSnapshot 做一张色块地图，同时让 A、B 独立实现规则。

// TODO(C): 实现 dispatchInput(command)、update(dt) 和 render(state)。
// 操作时先 dispatch，按 ActionResult 显示结果，再取新快照刷新画面。
// 每帧将 dt 原样传给 GameSession::update，返回的 OrderExpired 用于显示一次超时提示。
// 地图坐标以左上角为原点，行向下。转成 Cocos2d-x 坐标时把 Y 方向翻转一次。
// 按 layout 画墙和工位底图，再按 kitchen 更新角色朝向、手持物和台面物品。

// TODO(C): 接通暂停和结算界面。
// 按 phase 决定显示暂停层或结算层。继续和重开用 Resume、Restart，刷新快照后再绘制。
// 暂停和结算界面仍要响应自己的按钮。返回关卡选择时由场景层处理跳转。
// UI 上的炉子进度、订单倒计时和总时间一律读快照，跟随同一个游戏时钟。

// 首轮自验：角色可按键移动，按 E 能看到手持物变化，交出一盘番茄汤时只看到一次 +40。
// 这组文件目前只提供骨架，现有 HelloWorldScene 仍然是工程启动入口。
