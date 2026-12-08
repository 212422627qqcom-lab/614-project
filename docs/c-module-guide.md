# C 模块（场景、输入与界面）开发技术说明文档

本文档记录 `614-project`（限时餐厅）中 **C 负责人** 模块的完整设计、接口契约、每一步的实现原理、Cocos2d-x 核心概念以及 Git 协作与编译操作流程，用于日常开发对照、团队联调与期末答辩说明。

---

## 0. 工作区边界、Git 分支与构建规范

### 0.1 工作区与文件归属
本机工作目录结构如下：
- `e:\cocos2d-x-4.0\cocos2d-x-4.0\`：Cocos2d-x 4.0 引擎源码与预编译依赖（**只读，不修改，不纳入团队 Git**）。
- `e:\cocos2d-x-4.0\614-project\`：团队 GitHub 仓库工作区。

根据 [file-ownership.md](file-ownership.md)，C 的文件归属边界为：
- **C 独占修改**：
  - `Classes/Input/InputController.h`、`Classes/Input/InputController.cpp`
  - `Classes/UI/HudView.h`、`Classes/UI/HudView.cpp`
  - `Classes/Scenes/GameScene.h`、`Classes/Scenes/GameScene.cpp`
  - `Classes/Scenes/MenuScenes.h`、`Classes/Scenes/MenuScenes.cpp`
  - `Classes/AppDelegate.h`、`Classes/AppDelegate.cpp`（菜单就绪后切换启动场景）
  - `docs/c-module-guide.md`（本技术说明文档）
- **禁止改动**：
  - `Classes/Kitchen/*`（A 负责）
  - `Classes/Common/KitchenTypes.h`、`Classes/Session/*`（B 负责）
- **构建产物隔离**：所有 CMake 生成的工程文件与 `.exe` 均放在 `build/` 下，`.gitignore` 已忽略 `build/`、`.vs/`、`out/`，禁止提交构建产物。

### 0.2 Git 分支与提交流程
1. 从最新 `main` 切出独立开发分支：`git checkout -b feat/c-ui-scene`
2. 每完成一个独立子模块并验证编译通过后，单独提交一次 commit，保留清晰的个人开发轨迹（例如 `feat(input): implement InputController key mapping and debounce`）。
3. 推送到远端：`git push -u origin feat/c-ui-scene`，联调验收时在 GitHub 发起 Pull Request 合并至 `main`。

### 0.3 Windows 本机 CMake 配置与编译命令
```powershell
$sdk = 'e:\cocos2d-x-4.0\cocos2d-x-4.0'
$cmake = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

# 1. 配置工程（仅首次或修改 CMakeLists.txt 后执行）
& $cmake -S 'e:\cocos2d-x-4.0\614-project' -B 'e:\cocos2d-x-4.0\614-project\build' `
    -G 'Visual Studio 18 2026' -A Win32 `
    '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' `
    "-DCOCOS2DX_ROOT_PATH=$sdk"

# 2. 增量编译游戏主程序 Kitchen614
& $cmake --build 'e:\cocos2d-x-4.0\614-project\build' --config Debug --target Kitchen614 -- /m

# 3. 增量编译并运行 InputController 单元测试
& $cmake --build 'e:\cocos2d-x-4.0\614-project\build' --config Debug --target InputControllerTest -- /m
& 'e:\cocos2d-x-4.0\614-project\build\Debug\InputControllerTest.exe'
```
编译产物位于：`build/bin/Kitchen614/Debug/Kitchen614.exe` 与 `build/Debug/InputControllerTest.exe`。

### 0.4 在 Visual Studio 2026 中的具体操作流程
1. **打开解决方案**：在资源管理器双击 `e:\cocos2d-x-4.0\614-project\build\Kitchen614.slnx`（或在 VS 中选「打开项目或解决方案」）。
2. **确认构建配置**：顶部工具栏必须选择 **`Debug`** 和 **`Win32`**（x86），与 Cocos2d-x 4.0 预编译依赖匹配。
3. **运行单元测试（验收步骤 1）**：
   - 在右侧「解决方案资源管理器」找到 **`InputControllerTest`** 项目。
   - 右键点击 **`InputControllerTest`** → 选择 **「设为启动项目」**（名称会变粗）。
   - 按 **`Ctrl + F5`**（开始执行不调试），黑色控制台窗口会输出 `[PASS] All InputController unit tests passed (5/5).` 并停留等待按键关闭。
4. **运行游戏主程序（验收步骤 2~4）**：
   - 右键点击 **`Kitchen614`** → 选择 **「设为启动项目」**。
   - 按 **`F5`**（调试运行）或 **`Ctrl + F5`**（直接运行），弹出游戏窗口即可实操测试。
5. **改完代码后怎么刷新**：
   - 若只修改现有 `.h`/`.cpp`：直接在 VS 里按 `Ctrl + Shift + B`（生成）或 `F5` 即可自动增量编译。
   - 若修改了 `CMakeLists.txt` 或新增了 `.cpp` 文件：先重新执行一次 0.3 中的 CMake 配置命令，VS 会提示「项目已在外部修改」，点击「全部重新加载」即可。
6. **编码说明（`/utf-8`）**：在 `CMakeLists.txt` 中已为 MSVC 启用 `/utf-8`，确保 UTF-8 中文注释不会触发 C4819 吞行问题，同时保证后续中文 HUD 文本在 Windows 正常显示。

---

## 1. C 模块整体架构与接口契约

### 1.1 职责边界与数据流（MVC / 单向数据流思想）
在 ABC 三人协作架构中，**表现层（C）严禁直接修改游戏规则状态**（盘子内容、工位进度、订单列表、分数均由 A/B 维护）。C 只做两件事：
1. **输入上行**：把键盘/按钮事件翻译为 `kitchen::GameCommand`，发给规则层 `GameSession::dispatch(command)`。
2. **状态下行**：每帧调用 `GameSession::update(dt)` 推进时钟，再读取只读快照 `GameSnapshot` 渲染地图、角色、工位与 HUD。

```mermaid
flowchart LR
    Key["键盘 / 按钮事件"] --> Input["InputController (C)"]
    Input -->|GameCommand| Scene["GameScene (C)"]
    Scene -->|dispatch / update| Bridge["ISessionBridge (C 适配器)"]
    Bridge -->|联调模式| Session["GameSession (B)"]
    Bridge -->|独立自验模式| Mock["MockSessionBridge (C)"]
    Session --> World["KitchenWorld (A)"]
    Session -->|GameSnapshot / ActionResult / OrderExpired| Scene
    Scene --> MapRender["厨房地图与浮层渲染 (C)"]
    Scene --> Hud["HudView (C)"]
```

### 1.2 C 依赖的外部共用接口（来自 `KitchenTypes.h` 与 `GameSession.h`）
- **输入命令**：`GameCommand`（`MoveUp/Down/Left/Right`、`Interact`、`Process`、`Pause`、`Resume`、`Restart`）
- **操作反馈**：`ActionResult { ActionCode code; int scoreDelta; }`
- **超时通知**：`std::vector<OrderExpired>`（每张超时单仅通知一次）
- **渲染快照**：`GameSnapshot`
  - `layout`：字符网格地图（`#` 墙、`.` 地面、`T/L/P/B/C/H/A/W/S/X` 十类工位），原点 `{0, 0}` 在**左上角**，行向下增大。
  - `kitchen`：玩家位置 `playerPos`、朝向 `facing`、手持物 `heldItem`、各工位实时状态 `stations`（含占用物、切配步数 `cutSteps` 0~3、加热阶段 `heatPhase` 与秒数 `heatElapsedSec`）。
  - `orders`：当前生效订单列表（每单有独立 `id`、`dish`、`required` 配方明细、`remainingSec`）。
  - `score`、`targetScore`、`remainingSec`、`phase`（`NotStarted/Playing/Paused/Finished`）、`passed`。

---

## 2. 步骤 1：`InputController`（输入翻译与防连发）

**对应文件**：`Classes/Input/InputController.h`、`Classes/Input/InputController.cpp`

### 2.1 类职责与公开接口
`InputController` 是表现层与规则层之间的**命令翻译器（Adapter）**，不持有游戏状态，也不直接操作厨房或订单，只负责把 Cocos2d-x 的底层键盘事件转换成共用枚举 `GameCommand`：

| 方法 | 作用 |
| :--- | :--- |
| `bool onKeyPressed(KeyCode key, GamePhase phase, GameCommand& outCommand)` | 收到按下事件时先做去重检查，再按当前 `phase` 翻译为 `GameCommand`。有效返回 `true`，被屏蔽或未映射返回 `false` |
| `void onKeyReleased(KeyCode key)` | 收到松开事件时清除按键记录，允许下一次按下重新触发 |
| `void reset()` | 清空所有按住记录；在切场景、窗口失焦或重新开始时调用，防止出现“卡键” |
| `bool isKeyHeld(KeyCode key) const` | 只读查询某键是否处于按住状态（供调试或单元测试验证） |

### 2.2 核心实现原理
1. **防系统长按连发（去重集合）**
   - Windows/Cocos2d-x 在用户长按某个键时，会以系统重复速率持续回调 `onKeyPressed`。
   - 成员 `std::unordered_set<int> pressedKeys_` 记录当前所有已按下但未松开的键码（通过 `static_cast<int>(key)` 转换，避免依赖非标准的 `enum class` 哈希特化，同时符合 C++ 风格类型转换规范）。
   - `pressedKeys_.insert(keyId).second` 在键首次插入时返回 `true`，若已在集合中则返回 `false`，从而在 O(1) 时间内屏蔽掉所有重复事件，直到 `onKeyReleased` 将其 `erase`。
2. **按键与阶段感知映射（`mapKeyToCommand`）**
   - `Esc` 键根据 `phase` 动态映射：`Playing` → `GameCommand::Pause`，`Paused` → `GameCommand::Resume`，其余阶段忽略。
   - 非 `Playing` 阶段直接忽略移动/交互/切配键，防止暂停或结算时误操作。
   - 映射表：`W`/`↑` → `MoveUp`，`S`/`↓` → `MoveDown`，`A`/`←` → `MoveLeft`，`D`/`→` → `MoveRight`，`E` → `Interact`，`Space` → `Process`。
3. **面向对象与 C++ 特性要点（答辩可讲）**
   - **单一职责与封装**：把“按键去重状态”封装在私有成员 `pressedKeys_` 中，外部只能通过公开接口交互；纯映射逻辑拆为私有静态函数 `mapKeyToCommand`。
   - **C++ 特性**：STL 哈希容器 `std::unordered_set`、C++ 风格显式转换 `static_cast<int>`、`const` 成员函数 `isKeyHeld(...) const`。

### 2.3 单元测试与验收方法
**测试文件**：`tests/InputControllerTest.cpp`（放在仓库根目录 `tests/` 下，独立于 `Classes/`，不污染游戏主程序体积；在 `CMakeLists.txt` 中作为独立目标 `InputControllerTest` 构建）。

测试覆盖 5 组核心用例：
1. `testMovementMapping`：验证 `WASD`、方向键及大写锁定（`KEY_CAPITAL_W` 等）在 `Playing` 阶段均正确映射到 `MoveUp/Down/Left/Right`。
2. `testSingleTriggerAntiRepeat`：验证长按 `E` 或 `Space` 时第 2、3 次 `onKeyPressed` 返回 `false`，调用 `onKeyReleased` 后再按才返回 `true`。
3. `testPhaseAndEscapeHandling`：验证 `Esc` 在 `Playing` → `Pause`、在 `Paused` → `Resume`、在 `Finished`/`NotStarted` 忽略；验证 `Paused` 阶段移动/交互/切配全部被屏蔽。
4. `testResetClearsStuckKeys`：验证未收到松开事件时调用 `reset()` 可解除卡键。
5. `testUnmappedKeyIgnored`：验证未绑定按键（如 `Q`、`KEY_NONE`）返回 `false`。

**实际运行结果**：`[PASS] All InputController unit tests passed (5/5).`

### 2.4 本步 Git 提交操作
```powershell
cd e:\cocos2d-x-4.0\614-project
git status
git add Classes/Input/InputController.h Classes/Input/InputController.cpp tests/InputControllerTest.cpp CMakeLists.txt docs/c-module-guide.md
git commit -m "feat(input): implement InputController with unit tests"
```

---

## 3. 步骤 2：`HudView`（顶部状态栏、订单卡与操作反馈）

**对应文件**：`Classes/UI/HudView.h`、`Classes/UI/HudView.cpp`

### 3.1 类职责与公开接口
`HudView` 是纯只读的游戏内 HUD 组件，挂在 `GameScene` 上方（层级 `zOrder = 100`），只负责把快照与事件结果可视化，**不持有任何订单或分数逻辑**：

| 方法 | 作用 |
| :--- | :--- |
| `void attachTo(cocos2d::Node& parent)` | 一次性预创建顶部背景条、关卡/分数/倒计时文字、3 个可复用订单卡槽位以及底部反馈标签 |
| `void render(const GameSnapshot& state)` | 每帧根据 `state` 更新分数/目标分、总倒计时、阶段标签以及最多 3 张订单卡的内容与紧急高亮 |
| `void showFeedback(const ActionResult& result)` | 将 `ActionCode` 与 `scoreDelta` 转为中文提示并触发淡出动画（`ActionCode::Ok` 静默不刷屏） |
| `void showExpired(const OrderExpired& order)` | 在独立提示行显示某张订单超时，不与普通操作提示互相覆盖 |
| `dishName` / `foodName` / `foodStateName` / `formatRecipe` / `formatFeedback` / `formatExpired` / `formatTime` | 无状态 `static` 格式化工具函数，供 `HudView`、`GameScene` 复用且便于独立测试 |

### 3.2 核心实现原理与 Cocos2d-x 用法
1. **节点对象池 / 复用原则（防止内存泄漏与掉帧）**
   - `GameScene::update(dt)` 每秒会调用 `HudView::render()` 约 60 次。如果每帧重新 `create()` 新节点再删旧节点，会导致频繁分配/释放并产生闪烁。
   - 因此在 `attachTo()` 中用定长容器 `std::array<OrderCardSlot, 3> orderCards_` 预先创建 3 张订单卡（对应 `OrderManager` 最多 3 张并发订单的规则）。
   - 每帧 `updateOrderCards()` 只做两件事：超出当前订单数量的槽位 `setVisible(false)`；有效槽位 `setVisible(true)` 并调用 `Label::setString(...)` 更新文字、`DrawNode::clear()` 后重绘背景边框（剩余时间 `<= 10s` 时自动变红预警）。
2. **区分同菜多订单**
   - 每张订单卡标题格式为 `#<order.id> <菜名>`（例如 `#1 番茄汤`、`#2 番茄汤`），右侧显示各自独立的 `remainingSec`，下方直接遍历 `OrderSnapshot::required` 拼出所需食材与加工状态（如 `番茄(已切) + 生菜(已切)`）。
3. **自适应布局与中文渲染**
   - 所有坐标基于 `Director::getInstance()->getVisibleSize()` 和 `getVisibleOrigin()` 按比例计算，兼容默认 `480x320` 与正式 `960x640` 分辨率。
   - 文字使用 `Label::createWithSystemFont(..., "Microsoft YaHei", fontSize)`，配合 `CMakeLists.txt` 中的 `/utf-8`，无需额外字体文件即可清晰显示中文。
4. **反馈提示与动画**
   - `showFeedback()` 和 `showExpired()` 使用 Cocos2d-x 的 `Sequence(DelayTime, FadeOut)` 动作链实现自动淡出，每次新提示到来前先 `stopAllActions()` 并恢复 `setOpacity(255)`，确保连续操作时提示清晰不闪烁。

### 3.3 验收方法与本步 Git 提交
- **编译验收**：增量编译 `Kitchen614` 通过（0 Error，0 Warning）。
- **视觉与行为验收**：在下一步（步骤 3 `GameScene`）把 `HudView` 挂载到场景后，通过样例快照直接验证总分/目标分、同菜两张独立订单卡、交付 `+40` 提示、错误操作中文提示以及超时提示。
- **本步 Git 提交命令**：
```powershell
cd e:\cocos2d-x-4.0\614-project
git status
git add Classes/UI/HudView.h Classes/UI/HudView.cpp docs/c-module-guide.md
git commit -m "feat(ui): implement HudView with reusable order cards and action feedback"
```

---

## 4. 步骤 3：`GameScene`（厨房渲染、交互循环与会话适配）

**对应文件**：`Classes/Scenes/GameScene.h`、`Classes/Scenes/GameScene.cpp`

### 4.1 面向对象的核心设计：`ISessionBridge` 适配器与多态
为了在 B 尚未合并 `GameSession.cpp` 之前就能独立编译并完整测试厨房界面与操作，同时保证联调时零改动、零冲突，在 `GameScene.h` 中引入了抽象接口 `ISessionBridge`（依赖倒置 + 适配器模式）：
- `ISessionBridge` 定义 4 个纯虚方法：`startLevel(int)`、`dispatch(GameCommand)`、`update(float)`、`snapshot() const`，与 `GameSession` 公开接口一一对应。
- `GameScene` 通过 `std::unique_ptr<ISessionBridge> session_`（RAII 自动管理生命周期）只依赖抽象接口，不耦合具体实现。
- `GameScene.cpp` 顶部通过宏 `KITCHEN_USE_REAL_SESSION` 控制具体实现：
  - `0`（当前默认）：使用 `MockSessionBridge`，内置符合 `interface-contract.md` 的 1/2 关样例快照与迷你模拟（支持移动碰撞、切 3 下、炉子 5s 熟/8s 焦、装盘、同菜两单交单 +40、暂停冻结与重开重置）。
  - `1`（团队联调时）：改为 `1` 即自动实例化 `RealSessionBridge`，直接转发至 B 的 `kitchen::GameSession`。

### 4.2 坐标系变换与分层绘制原理
1. **左上角网格坐标 → Cocos2d-x 左下角屏幕坐标**
   - 协议约定 `layout.tiles` 原点 `{0, 0}` 在左上角、行向下增大；Cocos2d-x 原点在左下角、Y 向上增大。
   - `gridToScreenBottomLeft(GridPos pos)` 执行 Y 轴翻转：
     - `x = mapOriginX_ + pos.col * tileSize_`
     - `y = mapOriginY_ + (mapRows_ - 1 - pos.row) * tileSize_`
   - `tileSize_` 在 `rebuildStaticMap()` 中根据屏幕可用区域（扣除顶部 HUD 17% 与底部提示条 13%）自动计算并居中。
2. **层级划分（zOrder）**
   - `z = 0`：深色背景底板（`LayerColor`）
   - `z = 10`：`staticMapNode_`（仅在切换关卡时重绘墙体 `#` 与棋盘地板 `.`）
   - `z = 20 / 25`：`dynamicNode_` 与 `dynamicLabelsNode_`（每帧根据 `KitchenSnapshot` 绘制 10 类工位、占用物、切配 0~3 进度条、灶台加热/熟/焦进度条、蓝色玩家圆点、黄色朝向指示点与手持物）
   - `z = 90`：左下角「手持物文本」与右下角「快捷键提示」
   - `z = 100`：`HudView`（顶部状态栏、3 张订单卡、底部反馈与超时提示）
   - `z = 200 / 210`：`pauseLayer_`（暂停浮层）与 `resultLayer_`（结算浮层），均挂在同一个 `GameScene` 内，点击「继续」「重新开始」直接向当前 `session_` 发送 `Resume` / `Restart`。

### 4.3 键盘事件与防卡键机制
- `setupKeyboardInput()` 使用 `EventListenerKeyboard` 绑定当前场景，按下时读取 `session_->snapshot().phase` 交给 `InputController`，返回 `true` 时执行 `dispatchInput(cmd)`（先发命令、再弹反馈、最后拿新快照刷新画面）。
- 重写 `onExit()` 在离开场景时调用 `input_.reset()`，并在点击「重新开始」时同步重置按键集合，彻底避免切场景卡键。

### 4.4 本步 Git 提交操作
```powershell
cd e:\cocos2d-x-4.0\614-project
git status
git add Classes/Scenes/GameScene.h Classes/Scenes/GameScene.cpp docs/c-module-guide.md
git commit -m "feat(scene): implement GameScene rendering, overlays, and ISessionBridge"
```

---

## 5. 步骤 4：`MenuScenes` 与 `AppDelegate` 启动入口

**对应文件**：`Classes/Scenes/MenuScenes.h`、`Classes/Scenes/MenuScenes.cpp`、`Classes/Scenes/GameScene.cpp`、`Classes/AppDelegate.cpp`

### 5.1 场景跳转结构
- `createMainMenuScene()`（内部类 `MainMenuScene`）：
  - 提供「开始游戏」「操作说明」「退出游戏」三个按钮。
  - 「操作说明」使用同场景内的半透明浮层 `helpLayer_` 展示按键说明与 3 道菜谱规则，不产生多余场景栈。
- `createLevelSelectScene()`（内部类 `LevelSelectScene`）：
  - 提供「关卡 1：标准厨房」「关卡 2：分隔厨房」「返回主菜单」三个按钮。
  - 点击关卡调用 `GameScene::create(levelId)`；如果 `startLevel(levelId)` 返回 `false` 导致返回 `nullptr`，场景停留在选关页并在 `statusLabel_` 显示错误提示（符合 `interface-contract.md` 第 4 节约定）。
- `GameScene` 的暂停浮层与结算浮层「返回选关」按钮已接通 `createLevelSelectScene()`。
- `AppDelegate.cpp`：
  - 将设计分辨率从 `480×320` 调整为 `960×640`，让厨房网格、3 张订单卡与中文提示清晰可读。
  - 关闭左下角默认 FPS 统计文字，避免遮挡 `手持: ...` 状态标签。
  - 将启动场景从 `HelloWorld::createScene()` 切换为 `kitchen::createMainMenuScene()`。

### 5.2 本步 Git 提交操作
```powershell
cd e:\cocos2d-x-4.0\614-project
git status
git add Classes/Scenes/MenuScenes.cpp Classes/Scenes/GameScene.cpp Classes/AppDelegate.cpp docs/c-module-guide.md
git commit -m "feat(menu): implement main menu, level select, and switch app entry"
```

---

## 6. 完整实操验收清单与团队联调切换指南

### 6.1 在 Visual Studio 2026 中实操验收（无需等 A/B）
1. 打开 `build/Kitchen614.slnx`，确认顶部工具栏为 **`Debug | Win32`**。
2. **验单元测试**：右键 `InputControllerTest` → 设为启动项目 → `Ctrl + F5`，确认输出 `[PASS] All InputController unit tests passed (5/5).`。
3. **验游戏主程序**：右键 `Kitchen614` → 设为启动项目 → `F5`，逐项检查：
   - [ ] 启动直接进入「限时餐厅 · Kitchen 614」主菜单；点击「操作说明」可打开/关闭说明浮层。
   - [ ] 点击「开始游戏」进入选关页，分别进入关卡 1 与关卡 2，确认两张地图布局和订单不同。
   - [ ] **番茄汤完整流程（关卡 1）**：走到番茄箱按 `E` 拿生番茄 → 切菜台按 `E` 放下 → 连续按 3 次 `Space` 切配（观察进度条 1/3→2/3→3/3）→ 按 `E` 拿走 → 放到灶台等待 5 秒变熟（若等满 8 秒会变焦，可拿去垃圾桶丢弃）→ 去盘架拿盘或把熟番茄装盘 → 走到出餐口按 `E`。
   - [ ] **同菜两单与交付验收**：观察顶部 `#1 番茄汤` 与 `#2 番茄汤` 各自独立显示；成功出餐一次后，手持盘消失、仅消掉一张订单、底部显示绿色「交付成功 +40」、总分变为 `40 / 80`；原地再按一次 `E`，提示「请先装盘再出餐」且分数不变。
   - [ ] **暂停与重开验收**：按 `Esc` 弹出暂停层，观察总倒计时、订单倒计时与灶台加热条全部停止；点「继续游戏」恢复；点「重新开始」确认角色回到出生点、空手、分数归零、订单恢复。
   - [ ] **返回选关验收**：从暂停层或结算层点「返回选关」，确认能正常回到选关页且不出现卡键。

### 6.2 后续与 A、B 团队联调时的切换步骤
当 A 完成 `Classes/Kitchen/*` 且 B 完成 `Classes/Session/*` 并合并到 `main` 后：
1. 在 `feat/c-ui-scene` 分支拉取最新 `main`：`git fetch origin` → `git merge origin/main`。
2. 打开 `Classes/Scenes/GameScene.cpp`，将顶部第 11 行的开关改为 `1`：
   ```cpp
   #define KITCHEN_USE_REAL_SESSION 1
   ```
3. 重新编译 `Kitchen614`，即可由 B 的真实 `GameSession` 与 A 的真实 `KitchenWorld` 驱动整套 C 界面，无需修改任何渲染或输入代码。

### 6.3 推送到 GitHub 工作区
确认 `git status` 干净且只包含 C 归属的文件后，执行：
```powershell
cd e:\cocos2d-x-4.0\614-project
git push -u origin feat/c-ui-scene
```
然后在 GitHub 仓库页面发起从 `feat/c-ui-scene` 到 `main` 的 Pull Request，附上本步验收结果供队友审阅。
