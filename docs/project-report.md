# 限时餐厅｜课程项目报告

## 01　项目概况与验收路径

2026 年《程序设计范式》期末项目 · 选题二 · 614-project

限时餐厅是一款单人俯视角厨房游戏。玩家在有限时间内安排切配、加热与出餐。每次只能携带一件物品，厨房路线与炉子的取餐窗口都影响完成订单的顺序。结算依据为关卡结束时的总分。

| 项目 | 交付版本 |
|---|---|
| 代码基线 | v1.0.1 · 游戏逻辑沿用 v1.0.0，新增规则测试见 [c2c1e0c](https://github.com/212422627qqcom-lab/614-project/commit/c2c1e0c) |
| 技术环境 | Windows Win32 / C++ / Cocos2d-x 4.0 / VS 2026 / CMake 4.3 |
| 基础规模 | 2 张地图、4 种食材、5 道菜、每关 5 张订单 |
| 构建与启动 | 仓库根目录 README 提供构建命令。成品包解压后启动 Kitchen614.exe |

### 团队职责

| 成员与 Git 作者 | 自主负责的模块 | 可核查的开发记录 |
|---|---|---|
| A · xuaton | 厨房世界、玩家、工位和加工 | 5b4cb65、4eed0b1 |
| B · lucas | 公共数据、关卡、配方、订单和会话 | ad6d2dc、b5aa2de、5db6816、c2c1e0c |
| C · qianfanhuo666 | 菜单、输入、场景渲染、订单卡和反馈 | 3e91fe4、b948ea9、9acc5e0 |

### 建议验收路径

1. 进入第一关。朝墙移动，观察角色转向且不穿墙。取到食材后再取一次，观察手满提示。
2. 取空盘放在装盘台。番茄切三次后放进炉子，加热中暂停，观察三类时间是否同时冻结。
3. 满 5 秒取出熟番茄，装盘、取盘并交付。核对只消失一个订单、增加 40 分。烤土豆另得 30 分，时间结束时应达标。
4. 在第二关展示双炉和牛肉箱。尝试切牛肉并检查拒绝反馈，接着制作牛排或三食材牛腩。重开后核对分数、手持物与首单。

## 02　厨房、菜谱与关卡设计

玩家通过 WASD 或方向键控制位置与朝向，E 与面前工位交互，空格切配，Esc 暂停或继续。炉子在放入食材后开始计时，未满 5 秒不能取出，满 5 秒可取，满 8 秒烧焦。烧焦的食材和错误餐盘可以丢弃。

| 菜品 | 制作要求 | 基础分 |
|---|---|---:|
| 番茄汤 | 番茄切三次，再加热、装盘 | 40 |
| 田园沙拉 | 一份切番茄和一份切生菜，不加热 | 20 |
| 烤土豆 | 生土豆直接加热 | 30 |
| 牛排 | 生牛肉直接加热 | 45 |
| 番茄土豆牛腩 | 熟番茄、熟土豆、熟牛肉各一份，分开加热后同盘交付 | 80 |

### 两张厨房地图

```text
01   180 s / 60             02   150 s / 75
###########                 ###########
#T.L.C.H.B#                 #T.P.C.H.H#
#.........#                 #....#....#
#....W....#                 #..W.#.B.M#
#.........#                 #....#....#
#P.A.W.S.X#                 #L.A...S.X#
###########                 ###########
```

T / L / P / M 依次为番茄、生菜、土豆和牛肉箱。B 取盘，C 切配，H 加热，A 装盘，W 临时存放，S 出餐，X 丢弃。井号为墙，点为可走地面。

| 关卡 | 出现时刻 → 截止时刻（秒） | 设计目的 |
|---|---|---|
| 标准厨房 | 汤 0→90、土豆 25→90、沙拉 55→145、汤 90→180、土豆 120→180 | 单炉训练切配与加热，后半程有补单机会 |
| 分隔厨房 | 土豆 0→65、牛排 10→90、牛腩 30→150、沙拉 65→150、土豆 90→150 | 隔墙增加往返距离，双炉允许并行加工 |

第一关可用汤和沙拉正好取得 60 分。第二关可用烤土豆和牛排正好取得 75 分，或单独完成牛腩取得 80 分。提前达标仍可继续出餐，最终在时间归零时结算。

## 03　对象职责与面向对象设计

### 一帧中的数据流

```text
InputController → GameCommand → GameScene → GameSession
                                     ↓
             KitchenWorld    OrderManager    RecipeBook
                  ↓               ↓               ↓
             KitchenSnapshot   OrderSnapshot ← required()
                  └────────── GameSnapshot ────────┘
                              ↓
                        GameScene / HudView
```

GameScene 通过会话适配层提交命令，每帧推进游戏时间并读取快照。ActionResult 描述一次操作的结果，GameSnapshot 则描述绘制整帧所需的状态。区分两者后，刷新画面不会重新发单或重复加分。

| 对象 | 持有的数据与职责 |
|---|---|
| GameSession | 组合厨房、订单管理器、菜谱、关卡配置，维护一局的时间、分数和阶段 |
| KitchenWorld / Player | 维护地图、工位索引、位置、朝向及唯一手持槽，负责移动和交互 |
| Station 及派生类 | 各工位自行决定接收条件、加工进度和取出规则 |
| LevelLoader | loadLevel 函数按编号填充 LevelConfig。无效编号返回 false，原输出不被覆盖 |
| OrderManager | 消费出单计划，维护活动订单，处理过期、按编号完成和订单快照 |
| RecipeBook | 用同一配方表完成判菜、分数查询和订单卡原料查询 |
### 为什么工位要用多态

makeStation 根据地图字符创建具体对象。KitchenWorld 只定位玩家面前的工位，再通过 Station 的虚函数调用 interact。取料箱在空手时供应物品，炉子根据加工进度决定能否取出，垃圾桶清空手持物。同一个 E 键因此可触发不同规则。

```text
Station
  ├─ SupplyStation     CounterStation     CuttingStation
  ├─ StoveStation      PlatingStation
  └─ ServeStation      TrashStation
```

出餐是一个跨模块操作。GameSession 先识别 Serve，协调菜谱、活动订单和积分，再通知厨房收盘。工位对象不直接改写订单表。

## 04　表现层、输入与会话适配

| 表现层对象 | 主要职责 |
|---|---|
| InputController | 维护按住键集合屏蔽长按连发，按游戏阶段把键码翻译为 GameCommand，零规则指针便于独立单测 |
| ISessionBridge | 纯虚会话适配接口，通过依赖倒置隔离 GameScene 与 GameSession，支持联调与独立自测零侵入切换 |
| GameScene | 继承 cocos2d::Scene 作为总调度场景，负责动静分离绘图、Y 轴坐标翻转、同场景暂停/结算浮层与离场防卡键 |
| HudView / MenuScenes | 组合挂载 root_ 与 3 槽订单卡对象池，提供双行独立提示与 7 个静态译名函数；菜单类藏于匿名命名空间，仅暴露工厂函数 |

### 会话接口与组合式 HUD

GameScene 不直接依赖 B 的 GameSession，而是只持有纯虚基类指针 `std::unique_ptr<ISessionBridge>`。四个核心方法设为纯虚（`= 0`）以在编译期强制子类完整履约，析构函数声明为 `virtual` 以防止通过基类指针销毁子类时发生内存泄漏。开发期接入内置 `MockSessionBridge` 独立验证全部界面和边界提示，联调时通过对象适配器 `RealSessionBridge` 组合真实 `GameSession`，仅切换一行宏开关（`KITCHEN_USE_REAL_SESSION` `0 → 1`），整套渲染与交互代码零改动通过。

```text
GameScene ──► <<abstract>> ISessionBridge (virtual ~ISessionBridge)
                   ├─ RealSessionBridge final  (组合 GameSession，联调模式)
                   └─ MockSessionBridge final  (内置轻量模拟，独立自验)
```

在界面组织上，HudView 刻意不继承 `cocos2d::Node`，而是采用组合（`attachTo(Node&)` 挂载透明容器 `root_`），既使头文件保持前向声明、避免包含庞大的 `cocos2d.h`，又允许 `GameScene` 按值持有 `HudView hud_` 免去堆分配；顶部订单卡使用 `std::array<OrderCardSlot, 3>` 预创建复用，底部操作反馈与超时警告分设两行独立 Label 防止互相覆盖；暂停与结算界面采用同场景 `LayerColor` 浮层而非 `replaceScene`，确保 `GameScene` 及其持有的 `session_` 在暂停期间不被销毁。同时，`GameScene` 明确区分了三类内存所有权：`unique_ptr` 独占多态会话、值成员内嵌 `input_`/`hud_`、非所有权观察裸指针引用已交由 Cocos2d-x 引用计数树管理的渲染节点，避免双重释放。

## 05　订单、判菜与整局状态

### 两个编号解决不同问题

LevelLoader 按发单时刻排列 OrderSpec。开局调用 reset 后再执行 update(0.0)，使第 0 秒的计划立即生成活动订单。nextSpecIndex_ 指向下一条计划，nextOrderId_ 只为成功发出的订单递增。满三单时跳过计划，两个计数器因此可以不同。

每帧先删除已到期的活动订单，再用 while 处理所有已到发单时刻的计划。同一秒的两条计划会在同一帧被检查。有效时间为左闭右开区间，截止时刻等于计划发单时间加有效时长。跨帧时仍使用计划时间，已过期的未发计划直接跳过。

### 一盘菜如何变成分数

| 步骤 | 调用与判定 | 失败时的行为 |
|---|---|---|
| 1　读取 | tryGetHeldPlate 复制餐盘，暂时保留手持物 | 无盘返回 NeedPlate |
| 2　识别 | match 先检查数量，再比较食材种类和状态的计数表 | 焦糊返回 BurntDish，其他不匹配返回 WrongRecipe |
| 3　找单 | findOldestActive 按发出顺序寻找首个有效同菜订单 | 无匹配返回 NoActiveOrder |
| 4　完成 | complete 再检查 ID 和截止时间，删除一张有效订单 | 已完成或已过期的 ID 不再得分 |
| 5　结算 | consumeHeldPlate 收盘，points 加分，返回 Delivered 和分值 | 只有前面步骤成功才会执行 |

沙拉的计数表有两项，分别是切番茄 1 份和切生菜 1 份。交换装盘顺序，计数不变。换成两份切番茄，尽管总数量仍为 2，计数表也会不同。

### 暂停和重开的边界

```text
NotStarted → Playing ⇄ Paused
                ↓
             Finished
```

只有 Playing 会累计 dtSec。厨房与订单接收相同的累计秒数。暂停时 update 提前返回，移动和加工命令返回 NotPlaying。重开通过 startLevel 重建厨房、清空分数、重置计划并发出首单。未开局的快照只填阶段，避免读到尚未初始化的计分数据。

## 06　C++ 特性与扩展案例

### 设计选择如何解决具体问题

| C++ 特性 | 对应源码 | 解决的问题 |
|---|---|---|
| 类、继承与虚函数 | Kitchen/Station.h | 让取料、切配、加热和丢弃共用交互入口，工位自行实现行为 |
| 组合与封装 | Session/GameSession.h、OrderManager.h | 会话协调一局，活动列表和编号由订单管理器私有维护，防止 UI 直接改写 |
| STL map 与 pair | Session/RecipeBook.cpp | 以种类和加工状态作为复合键，同时处理无序装盘和重复数量 |
| vector 迭代器 | Session/OrderManager.cpp | erase 返回下一有效位置，连续两个过期订单也不会漏掉第二个 |
| unique_ptr 与移动语义 | Kitchen/KitchenWorld.h、.cpp | 不同派生对象可由同一容器独占管理，避免对象切片，重置时按所有权释放 |
| 函数重载 | Kitchen/Station.cpp | makeIngredient 既支持只给种类并默认生食，也支持明确传入状态 |
| Lambda 回调 | Scenes/MenuScenes.cpp、GameScene.cpp | 关卡与浮层按钮绑定不同关卡号或命令，按键监听按需捕获 `[this]` 复用调度逻辑 |
| 纯虚接口与虚析构 | Scenes/GameScene.h | `ISessionBridge` 强制实现类履约，虚析构保障多态 `unique_ptr` 安全释放整局会话 |
| unordered_set 与 std::array | Input/InputController.h、UI/HudView.h | `unordered_set<int>` 实现 O(1) 按键防连发；定长 `std::array` 构建 3 槽订单卡对象池，60FPS 零重复创建 |
| 前向声明与匿名命名空间 | UI/HudView.h、Scenes/MenuScenes.cpp | 头文件以 `class Label;` 等前向声明隔离引擎头；菜单类隐藏在 `.cpp` 匿名命名空间，只暴露工厂函数 |
| override、const 与 static 纯函数 | Scenes/GameScene.h、UI/HudView.h | `override` 防止生命周期重写签名错误；7 个 `public static` 译名函数供 HUD 与场景复用，保持单一事实来源 |

### 扩展案例：增加牛肉、牛排和番茄土豆牛腩

1. B 在 Common/KitchenTypes.h 约定 Beef、BeefBox 与两道菜品 ID，在 LevelLoader.h 以 M 标记供应点，加入出单计划。
2. A 在 makeStation 复用 SupplyStation，给炉子接收表增加生牛肉。切配台拒绝牛肉，失败时保留手中物品。
3. B 在 RecipeBook 的配方表登记熟牛肉 45 分、三份熟食组合 80 分。原有计数匹配支持不同装盘顺序。
4. C 仅在 `GameScene.cpp`（补充 `BeefBox` 配色/简称、`Beef` 食材色与 3 料盘圆点紧凑排布）、`HudView.cpp`（补充 2 道菜名与 1 种食材名，`formatRecipe` 自动兼容 3 料拼接）和 `MenuScenes.cpp`（更新帮助页说明与第 2 关文案）做增量映射，4 个 C 头文件、输入控制器与主循环均零改动。

这次扩展保留了订单生成算法、移动碰撞和计分流程。代价是菜单帮助文字与配方表分别维护，调整数值时需要一起复核。当前第一关选关文字遗漏了烤土豆，实际订单以 LevelLoader.h 为准。

## 07　规则测试与验证结果

### 四组自动化测试

在 Windows Win32 环境中分别运行 Debug 和 Release。两种配置均通过 17 个用例。CTest 按程序汇总为 4 组，组内检查使用 RuleCheck.h，Release 下也会执行。测试失败时输出用例名、源码位置和失败条件。

| 程序 | 用例数 | 验证重点 |
|---|---:|---|
| RecipeBookTest | 4 | 五道菜的分值、沙拉换序、牛腩 6 种排列、失败时不改输出 |
| LevelLoaderTest | 3 | 两关的出生点、时限和计划容量，无效编号不覆盖原配置 |
| OrderManagerTest | 5 | 同秒发单、重复完成、恰好到期、满单跳过、跨帧和重置 |
| GameSessionTest | 5 | 用真实命令移动、取放、加工和交付，验证暂停、重开和结算 |

### 复核方式

安装 CMake 和 MSVC 后，从仓库根目录执行以下命令。独立配置测试目录无需 Cocos2d-x。若 CMake 未加入 PATH，可使用 README 中的完整路径。

```text
cmake -S tests -B build/rules -G "Visual Studio 18 2026" -A Win32
cmake --build build/rules --config Release --target RuleTests
ctest --test-dir build/rules -C Release -L rules -V
```

### 测试证据

在 Windows 本机重新构建 Release，生成 Kitchen614.exe。输入、厨房和规则测试可按 README 重跑。v1.0.0 发布后的源码补充了 RuleTests，前三组独立验证配方、关卡和订单，GameSessionTest 通过真实移动、加工和交付命令验证整局。以下为可复现的测试场景。

| 检查 | 结果与复核方式 |
|---|---|
| 输入控制 | tests/InputControllerTest.cpp 的 5 项测试通过 |
| 厨房交互 | tests/test_kitchen.cpp 全部通过，覆盖番茄汤流程和炉子时间边界 |
| 第一关 | 交汤得 40 分，提前交沙拉保留餐盘，第 55 秒再次交付后恰好 60 分，到时达标，重开归零 |
| 第二关 | 牛肉切配被拒，暂停期间炉子未继续加热。依次交土豆、牛排、牛腩，累计 30、75、155 分 |
| 错误交付 | 烧焦土豆交付返回 BurntDish，分数保持 0，可丢弃。到时未达标 |
| 同菜订单 | 两张沙拉同时出现，优先完成首张。重复完成失败，另一张到达截止时间后不能完成 |

## 08　工程交付与来源说明

### 工程实践与已知限制

Git 历史保留分工和合并过程。可运行 git log --oneline --graph --all 查看分支集成，并用 git show 4eed0b1 查看工位扩展。可核查的加分材料包括独立测试、工位所有权管理、可复现构建说明和交互反馈。当前版未实现连击或双人模式。

本地链接仍有 LNK4098 运行库冲突警告。逻辑测试不能覆盖界面遮挡、实际操作节奏或其他电脑的运行库环境。最终交付前应在另一台 Windows 电脑完整解压试玩。切好的土豆当前没有对应配方，应直接加热生土豆。

### 交付物与版本

GitHub 发布页提供游戏压缩包和项目报告，源代码可通过同一版本标签下载。请完整解压游戏包并启动 Kitchen614.exe。v1.0.1 保留原有游戏规则，增加可复现的测试与说明。README 列出构建、运行和复核步骤。B 的代码问答节选见下方附件。

### AI 使用与来源

B 使用 Codex 辅助划分接口、搭建工程、解释和检查 Session 逻辑、补充公共类型、生成牛肉配方和关卡配置、编写临时验证程序和 tests 下的规则测试、整理注释及文档。涉及 Common/KitchenTypes.h、Session 下四组文件、CMake 工程、README 和 docs。[下载 B 的 AI 代码问答与模块对照（ZIP）](B-AI-records.zip)。附件按 7 个主题收录 64 组问答，解压后打开 B-问答记录.html 即可按主题浏览。

C 使用 Antigravity 辅助拆解 C 模块架构、编写并调试 InputController、HudView、GameScene（含 ISessionBridge 适配层）、MenuScenes、AppDelegate 启动入口及 InputControllerTest 单元测试，并在联调与扩展阶段协助接入真实 GameSession、排查 MSVC UTF-8 编码（`/utf-8`）与命名冲突（C2872）、补充牛肉相关视觉映射及完善报告 C 部分内容。[查看 C 的游戏开发核心对话记录（Markdown）](C-AI-records.md)（按 3 个开发阶段收录 18 轮核心设计与编码对话）。A 的 AI 使用记录见 [A-AI-records..md](A-AI-records..md)。


玩法来源为课程选题二。引擎、模板、运行库、图片和字体的出处与许可范围见 [第三方说明](third-party.md) 和 [声明附录](third-party-notices.txt)。项目未把引擎源码复制进团队业务模块。
