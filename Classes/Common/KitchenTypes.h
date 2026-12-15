#pragma once

#include <string>
#include <vector>

namespace kitchen {

// 地图以左上角为原点。行号向下增大，列号向右增大。
struct GridPos {
    int row;
    int col;
};

enum class Direction { Up, Down, Left, Right };
enum class FoodType { Tomato, Lettuce, Potato, Beef };
enum class FoodState { Raw, Chopped, Cooked, Burnt };
enum class DishId {
    TomatoSoup, Salad, BakedPotato,
    Steak,                  // 牛排
    TomatoPotatoBeefStew    // 番茄土豆牛腩
};

struct Ingredient {
    FoodType type;
    FoodState state;
};

struct Plate {
    // 每份食材占一项。判菜检查种类、加工状态和数量，装盘顺序不限。
    std::vector<Ingredient> ingredients;
};

enum class ItemKind { None, Ingredient, Plate };

struct ItemSnapshot {
    // kind 决定读哪个字段。None 表示没有物品，另外两种分别读取 ingredient 或 plate。
    ItemKind kind;
    Ingredient ingredient;
    Plate plate;
};

enum class StationKind {
    None, TomatoBox, LettuceBox, PotatoBox, PlateRack, CuttingBoard,
    Stove, PlatingTable, Counter, Serve, Trash, BeefBox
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
    // 单次操作增加的分数，仅在 Delivered 时填写交付得分。
    int scoreDelta;
};

enum class GamePhase { NotStarted, Playing, Paused, Finished };

struct OrderSnapshot {
    int id;
    DishId dish;
    // 当前订单要求的食材和加工状态，供订单卡显示。
    std::vector<Ingredient> required;
    double remainingSec;
};

struct OrderExpired {
    // 某张订单本帧刚超时的通知，界面用它显示一次反馈。
    int id;
    DishId dish;
};

struct GameSnapshot {
    // 汇总 A 提供的厨房数据和 B 提供的订单、分数等数据，交给 C 绘制。
    int levelId;
    KitchenLayout layout;
    KitchenSnapshot kitchen;
    std::vector<OrderSnapshot> orders;
    int score;
    int targetScore;
    double remainingSec;
    GamePhase phase;
    // 只有 phase 为 Finished 时才用来判断是否达标。
    bool passed;
};

} // namespace kitchen

namespace kitchen {

struct OrderSpec {
    // spawnAtSec 从开局起算。lifetimeSec 表示订单发出后还能保留多久。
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
