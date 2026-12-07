# 限时餐厅文件分工与验收清单

这份清单用于开发和 PR 验收。当前工程骨架可以启动，A、B、C 的功能仍按各源文件里的 `TODO(A)`、`TODO(B)`、`TODO(C)` 开发。跨模块的方法、参数和数据结构见 [ABC 联调接口约定](interface-contract.md)。

## A · 厨房操作与工位

| 文件 | 负责的成果 | 怎么检查 |
| --- | --- | --- |
| [KitchenWorld.h](../Classes/Kitchen/KitchenWorld.h)、[KitchenWorld.cpp](../Classes/Kitchen/KitchenWorld.cpp) | 读地图、移动碰撞、识别面前工位、分发交互、导出厨房快照。提供读盘和收盘接口给 B | 撞墙时位置不变、朝向更新。到出餐口时识别为 `Serve`。读盘后手里仍然有盘，B 确认成功并调用收盘接口后才清空 |
| [Player.h](../Classes/Kitchen/Player.h)、[Player.cpp](../Classes/Kitchen/Player.cpp) | 玩家行列、朝向、手持物。重置到出生点 | 手上只有一个物品槽。手满时取料失败且手中内容不变。重开后回到出生点并空手 |
| [Station.h](../Classes/Kitchen/Station.h)、[Station.cpp](../Classes/Kitchen/Station.cpp) | 取料、取放、切配、加热、装盘和丢弃 | 切三次才完成，炉子第 5 秒完成、第 8 秒烧焦。放置失败不吞物品，能清掉烧焦食材 |

**首轮交付**：在第一张地图走到正确工位，拿到一盘仅含一份煮熟番茄的餐盘。请 B 用 `tryGetHeldPlate` 检查数据。

## B · 菜谱、订单与整局规则

| 文件 | 负责的成果 | 怎么检查 |
| --- | --- | --- |
| [KitchenTypes.h](../Classes/Common/KitchenTypes.h) | 共用地图坐标、餐盘、命令、操作结果和快照 | A 和 C 都能使用相同字段。改公开类型前请两位调用方确认 |
| [RecipeBook.h](../Classes/Session/RecipeBook.h)、[RecipeBook.cpp](../Classes/Session/RecipeBook.cpp) | 判菜、查询分值、给订单卡提供配方 | 一份煮熟番茄匹配番茄汤，值 40 分。生的、烧焦的、多出的食材都不匹配。交换沙拉装盘顺序不影响判定 |
| [OrderManager.h](../Classes/Session/OrderManager.h)、[OrderManager.cpp](../Classes/Session/OrderManager.cpp) | 发单、独立截止时间、按顺序匹配同菜订单 | 同菜两张订单时交一次只消一张。到达截止时间后交不了。每张超时单只通知一次 |
| [LevelLoader.h](../Classes/Session/LevelLoader.h)、[LevelLoader.cpp](../Classes/Session/LevelLoader.cpp) | 两张地图、开局配置、目标分和出单计划 | 首轮关卡在第 0 秒发番茄汤单，所需工位都可达。后续第二张图布局或订单有区别 |
| [GameSession.h](../Classes/Session/GameSession.h)、[GameSession.cpp](../Classes/Session/GameSession.cpp) | 开局、命令路由、出餐、计分、统一时钟、暂停和重开 | 成功交付后盘、订单和分数同时更新。失败保留餐盘。暂停时三类计时都停止，重开后恢复初始状态 |

**首轮交付**：先用手写餐盘验证判菜和一张订单的结算，再接 A 的真实盘子。给 C 的 `snapshot()` 能看出订单消失、分数增加。

## C · 场景、输入和界面

| 文件 | 负责的成果 | 怎么检查 |
| --- | --- | --- |
| [InputController.h](../Classes/Input/InputController.h)、[InputController.cpp](../Classes/Input/InputController.cpp) | 把键盘事件转换为共用命令 | 移动键方向正确，长按 E 或空格只触发一次，松开后可以再按 |
| [GameScene.h](../Classes/Scenes/GameScene.h)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | 厨房画面、场景和规则的接入、暂停与结算界面 | 能根据快照绘制玩家、工位和手持物，点重开能看到状态重置 |
| [HudView.h](../Classes/UI/HudView.h)、[HudView.cpp](../Classes/UI/HudView.cpp) | 分数、订单卡、倒计时、操作和超时反馈 | 同菜两张单各一张卡。成功显示一次「+40」，失败时能看出原因 |
| [MenuScenes.h](../Classes/Scenes/MenuScenes.h)、[MenuScenes.cpp](../Classes/Scenes/MenuScenes.cpp) | 主菜单和关卡选择 | 能选关、进游戏、从游戏返回菜单 |
| [AppDelegate.h](../Classes/AppDelegate.h)、[AppDelegate.cpp](../Classes/AppDelegate.cpp)、[Resources/](../Resources/) | 菜单可用后切换启动场景，整理界面资源和来源 | 目前用 HelloWorldScene 验证骨架。以后程序启动能进主菜单，打包目录下能加载资源 |

**首轮交付**：先用样例快照画色块地图和订单卡，接入真实状态后，让队友能操作做出番茄汤，并看见交付反馈。

## 共用文件和合并检查

- [CMakeLists.txt](../CMakeLists.txt)、[.gitignore](../.gitignore)、[README.md](../README.md) 和 [联调接口](interface-contract.md) 是共用文件。新增源文件的人负责把它加入 CMake；构建、启动和资源说明由 C 整理，其他成员帮忙验证。
- A 的厨房接口请 B 试接。B 的整局接口请 C 试接。C 的界面请 A 操作一遍。每个 PR 写清改了哪些文件、怎么验证。
- **骨架提交的验收**：能够配置、编译并打开 Kitchen Prototype；A、B、C 都有自己的文件和接口；`build/`、`.vs/` 不进入提交。
- **首轮联调的验收**：同一个 `main` 上完成取番茄、切配、加热、装盘、出餐。交付成功后盘消失、订单消失、分数加 40。再按一次 E，分数保持不变。
