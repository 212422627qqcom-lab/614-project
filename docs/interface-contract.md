# 限时餐厅 ABC 联调接口约定（第 2 版）

**A 写 `KitchenWorld`，我（B）写 `RecipeBook`、`OrderManager`、`LevelConfig` 和 `GameSession`，C 写 Cocos2d-x 的 `GameScene`。** 运行时是 C 把玩家操作发给 B，B 再调用 A，最后把画面需要的数据给 C。首轮先跑通番茄汤。

| 代码归属 | 负责人 | 给谁用 |
|---|---|---|
| `KitchenTypes.h` | B 先提交，A、C 一起确认 | 三个人都包含同一份头文件，统一数据类型、枚举和单位 |
| `KitchenWorld.h/.cpp` | A | B 调用。A 的玩家、工位等内部类可以自行组织 |
| `RecipeBook`、`OrderManager`、`LevelConfig`、`GameSession` | B | 前三个由 B 在规则层使用。C 只通过 `GameSession` 进入规则层 |
| `GameScene.h/.cpp`、菜单和画面资源 | C | 接键盘、绘制状态、显示反馈，由 Cocos2d-x 调用 |

## 1. 共用类型，B 实现 `KitchenTypes.h`

这份头文件用普通 C++11。下方三个 C++ 代码块按顺序放进同一个头文件。三方共用这些类型，工位、餐盘和订单的数据就能直接对接。

```cpp
#pragma once

#include <string>
#include <vector>

namespace kitchen {

struct GridPos {
    int row;
    int col;
};

enum class Direction { Up, Down, Left, Right };
enum class FoodType { Tomato, Lettuce, Potato };
enum class FoodState { Raw, Chopped, Cooked, Burnt };
enum class DishId { TomatoSoup, Salad, BakedPotato };

struct Ingredient {
    FoodType type;
    FoodState state;
};

struct Plate {
    std::vector<Ingredient> ingredients;
};

enum class ItemKind { None, Ingredient, Plate };

struct ItemSnapshot {
    ItemKind kind;
    Ingredient ingredient;
    Plate plate;
};

enum class StationKind {
    None, TomatoBox, LettuceBox, PotatoBox, PlateRack, CuttingBoard,
    Stove, PlatingTable, Counter, Serve, Trash
};

enum class HeatPhase { None, Heating, Ready, Burnt };

struct KitchenLayout {
    std::vector<std::string> tiles;
    GridPos spawn;
    Direction initialFacing;
};

struct StationSnapshot {
    GridPos pos;
    StationKind kind;
    ItemSnapshot item;
    int cutSteps;
    HeatPhase heatPhase;
    double heatElapsedSec;
};

struct KitchenSnapshot {
    GridPos playerPos;
    Direction facing;
    ItemSnapshot heldItem;
    std::vector<StationSnapshot> stations;
};

} // namespace kitchen
```

- 坐标从左上角的 `{0, 0}` 开始，行号向下增大，列号向右增大。上下左右对应 `{-1, 0}`、`{+1, 0}`、`{0, -1}`、`{0, +1}`。C 负责转成屏幕坐标。
- 地图每行等长。`#` 是墙，`.` 是地面。`T/L/P/B/C/H/A/W/S/X` 依次是番茄箱、生菜箱、土豆箱、盘架、切配台、炉子、装盘台、普通台面、出餐口、垃圾桶。出生点放在 `spawn`，发给 A、C 的地图里该格是 `.`。
- `ItemSnapshot` 用 `kind` 指明读哪个成员。空手或空台是 `None`，一份食材读 `ingredient`，端盘读 `plate`。空盘的 `ingredients` 是空列表。
- `cutSteps` 的范围是 0～3，非切配台填 0。炉子以 `heatPhase` 区分加热中、完成、烧焦，`heatElapsedSec` 是已经加热的秒数。没有正在计时的食材时填 0。

```cpp
namespace kitchen {

enum class GameCommand {
    MoveUp, MoveDown, MoveLeft, MoveRight,
    Interact, Process, Pause, Resume, Restart
};

enum class ActionCode {
    Ok, Blocked, NoStation, HandsFull, EmptyHands,
    StationOccupied, StationEmpty, InvalidItem,
    CutProgress, CutReady, HeatingInProgress,
    NeedPlate, BurntDish, WrongRecipe, NoActiveOrder, Delivered,
    NotPlaying, InvalidPhase
};

struct ActionResult {
    ActionCode code;
    int scoreDelta;
};

enum class GamePhase { NotStarted, Playing, Paused, Finished };

struct OrderSnapshot {
    int id;
    DishId dish;
    std::vector<Ingredient> required;
    double remainingSec;
};

struct OrderExpired {
    int id;
    DishId dish;
};

struct GameSnapshot {
    int levelId;
    KitchenLayout layout;
    KitchenSnapshot kitchen;
    std::vector<OrderSnapshot> orders;
    int score;
    int targetScore;
    double remainingSec;
    GamePhase phase;
    bool passed;
};

} // namespace kitchen
```

`ActionResult` 表示一次操作的结果。`scoreDelta` 只有 `Delivered` 时大于 0。C 根据 `code` 显示提示，比如 `HandsFull` 显示「手上已有物品」，`HeatingInProgress` 显示「还在加热」，`NoActiveOrder` 显示「没有这道菜的有效订单」。`GameSnapshot` 是整个画面的数据副本，C 按其中的数据绘制。`passed` 在 `Finished` 状态下才当成结算结果使用。

```cpp
namespace kitchen {

struct OrderSpec {
    double spawnAtSec;
    DishId dish;
    double lifetimeSec;
};

struct LevelConfig {
    int id;
    KitchenLayout layout;
    double durationSec;
    int targetScore;
    std::vector<OrderSpec> orderSchedule;
};

} // namespace kitchen
```

`LevelConfig` 由 B 提供。第一周只做关卡 `1`，在游戏时间第 0 秒发一张番茄汤订单。后续再增加关卡 `2` 和多张订单。配置里的所有时间都以秒为单位。

## 2. A 实现 `KitchenWorld`，B 来调用

以下声明是 `KitchenWorld` 的公开接口。A 在自己的类里补玩家、工位和手持物等私有数据。

```cpp
namespace kitchen {

class KitchenWorld {
public:
    void reset(const KitchenLayout& layout);
    ActionResult move(Direction dir);
    StationKind stationAhead() const;
    ActionResult interact(double nowSec);
    ActionResult process();
    void update(double nowSec);
    bool tryGetHeldPlate(Plate& out) const;
    void consumeHeldPlate();
    KitchenSnapshot snapshot() const;
};

} // namespace kitchen
```

| 方法 | 参数和行为 |
|---|---|
| `reset(layout)` | 用布局创建玩家和工位，清空上一局所有物品及进度。 |
| `move(dir)` | 尝试走一格，成功返回 `Ok`，被挡返回 `Blocked`。被挡时仍转向。 |
| `stationAhead()` | 查面前格。越界、墙或地面返回 `None`，出餐口返回 `Serve`。 |
| `interact(nowSec)` | 处理取料、取放、上炉、装盘、丢弃。上炉时保存当前游戏时间。进行出餐时，B 会先识别 `Serve` 并自己处理。 |
| `process()` | 对面前的切配台切一下，返回 `CutProgress` 或 `CutReady`。无效操作返回对应失败码。 |
| `update(nowSec)` | 这里传的是本局已经过去的时间。炉子达到 5 秒完成，达到 8 秒烧焦。切过的番茄和生土豆才允许上炉。 |
| `tryGetHeldPlate(out)` | 有盘时复制整盘并返回 `true`，玩家继续拿着原盘。手空或手里是单个食材时返回 `false`。 |
| `consumeHeldPlate()` | 清空手持盘。B 在同一次交付里确认匹配成功后调用。 |
| `snapshot()` | 返回厨房当前状态的副本，供 B 汇总到 `GameSnapshot`。 |

## 3. 我（B）要实现的接口

### B 给 C 的入口是 `GameSession`

以下是 C 直接调用的四个方法。B 在内部持有 A 的 `KitchenWorld`、自己的 `RecipeBook` 和 `OrderManager`，以及当前关卡、分数和游戏时间。

```cpp
namespace kitchen {

class GameSession {
public:
    bool startLevel(int levelId);
    ActionResult dispatch(GameCommand command);
    std::vector<OrderExpired> update(float dtSec);
    GameSnapshot snapshot() const;
};

} // namespace kitchen
```

| 方法 | 输入 | B 必须完成的工作 |
|---|---|---|
| `startLevel(levelId)` | 关卡编号，最终支持 1、2 | 读取配置，重置厨房、分数、时间和订单，发出第 0 秒的订单，进入 `Playing`。编号不存在时返回 `false`。 |
| `dispatch(command)` | 一条移动、交互、切配、暂停、继续或重开命令 | 根据局状态判断能否执行。移动和切配交给 A。交互先查面前的工位，遇到 `Serve` 走 B 的出餐判定，其他工位交给 A。返回操作结果。 |
| `update(dtSec)` | 两帧之间经过的秒数，由 C 每帧传入 | 仅在 `Playing` 推进本局时间。用累计时间更新 A 的炉子、订单和关卡。返回这一帧超时的订单，每张只通知一次。关卡倒计时到 0 时进入 `Finished`，记录是否达标。 |
| `snapshot()` | 无 | 汇总 A 的厨房状态、B 的订单、分数、时间和局状态。C 可以在任何局状态下读取。 |

状态约定：`Pause` 让 `Playing` 进入 `Paused`，`Resume` 恢复到 `Playing`。`Restart` 在已选关卡时重新开始同一张图。暂停、结算和未开局时，移动、交互、切配返回 `NotPlaying`。暂停时关卡、炉子和订单三类计时都停住。

### B 自己实现的模块

以下声明用来划分 B 模块的职责。各类的私有成员和方法实现由 B 在自己的分支补齐。

```cpp
namespace kitchen {

class RecipeBook {
public:
    bool match(const Plate& plate, DishId& outDish) const;
    int points(DishId dish) const;
    std::vector<Ingredient> required(DishId dish) const;
};

class OrderManager {
public:
    void reset(const LevelConfig& level);
    std::vector<OrderExpired> update(double nowSec);
    int findOldestActive(DishId dish, double nowSec) const;
    bool complete(int orderId, double nowSec);
    std::vector<OrderSnapshot> snapshot(
        double nowSec, const RecipeBook& recipes) const;
};

bool loadLevel(int levelId, LevelConfig& out);

} // namespace kitchen
```

| B 模块 | 具体要写什么 |
|---|---|
| `RecipeBook` | `match` 按食材种类、状态和数量精确匹配，装盘顺序任意。番茄汤是煮好的番茄 ×1，40 分。沙拉是切好的番茄和生菜各 ×1，20 分。烤土豆是烤好的土豆 ×1，30 分。`required` 给订单卡提供配方。 |
| `OrderManager` | 用配置发单、生成从 1 开始的递增订单 ID、移除超时单、提供每单剩余秒数。每次更新先处理超时，再按计划发单。有效订单最多 3 张，名额已满时跳过本次计划。`findOldestActive` 返回同菜中最早的有效订单 ID，没找到返回 0。`complete` 只移除指定且仍有效的一张订单。 |
| `loadLevel` | 根据编号填充地图、时长、目标分和出单计划。首轮提供关卡 1 的可玩配置，关卡 2 后续补齐。 |
| `GameSession` | 负责命令路由、唯一的游戏时钟、开局暂停重开结算，以及交付成功后的计分。 |

**出餐顺序由 B 实现**：调用 `stationAhead()` 确认是出餐口，再调用 `tryGetHeldPlate()` 检查手里有没有盘。依次检查烧焦、菜谱和有效订单。失败时返回 `NeedPlate`、`BurntDish`、`WrongRecipe` 或 `NoActiveOrder`。只有 `complete()` 成功，才调用 A 的 `consumeHeldPlate()`、加分并返回 `Delivered`。没有成功结算时，手持盘、分数和有效订单保持原状态。游戏时间达到订单截止时间时，该订单已经失效。

## 4. C 实现 `GameScene`，通过 `GameSession` 联调

| C 要写的接口或入口 | 输入和用法 |
|---|---|
| 关卡选择入口 | 接收 `levelId`，调用 `session.startLevel(levelId)`。成功后画初始地图和订单，失败时停留在关卡选择并提示。 |
| 键盘按下和松开回调 | Cocos2d-x 提供按键。C 将 WASD 转成四个移动命令，`E` 转成 `Interact`，空格转成 `Process`，`Esc` 用来暂停或继续。交互和切配做单次触发，松开后才能再次触发。 |
| `GameScene::update(float dt)` | 每帧把 `dt` 原样传给 `session.update(dt)`。有超时订单就用返回的 `OrderExpired` 显示提示，然后读取 `session.snapshot()` 刷新画面。 |
| `render(const GameSnapshot& state)` | C 自己的绘制函数。根据 `layout` 画地图，根据 `kitchen` 画角色、手持物和工位，根据 `orders`、分数和时间更新 HUD。 |
| `showFeedback(const ActionResult& result)` | C 自己的提示函数。将 `code` 和 `scoreDelta` 转成界面文字或动画，例如「交付成功 +40」。 |
| 暂停与结算按钮 | 继续和重开分别发 `Resume`、`Restart`，刷新画面。返回关卡选择由 C 切换场景。 |

## 5. 第一周怎样并行，怎样验收

1. **先合公共头文件。** B 提交 `KitchenTypes.h` 和本接口说明。A 看地图、盘子和工位状态，C 看命令、结算和显示字段。大家从合入后的 `main` 开自己的分支。
2. **各自先有一个可验证的结果。** A 用小地图加工一份番茄并装盘。B 用手写餐盘发一张订单，验证正确交付得 40 分。C 用手写的 `GameSnapshot` 画出地图、工位和订单卡。
3. **12 月 12 日在同一个 `main` 验收。** 取番茄、切配、加热、装盘，在出餐口按 `E`。成功时手持盘消失、番茄汤订单消失、分数增加 40。再按一次 `E`，分数保持不变。
