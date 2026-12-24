#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// 标准厨房。地图按行存储，出生点使用从零开始的行、列坐标。
constexpr int kLevel1Id = 1;
const std::vector<std::string> kLevel1Tiles = {
    "###########",
    "#T.L.C.H.B#",
    "#.........#",
    "#....W....#",
    "#.........#",
    "#P.A.W.S.X#",
    "###########",
};

constexpr GridPos kLevel1Spawn{3, 2};
constexpr Direction kLevel1InitialFacing = Direction::Up;
constexpr double kLevel1DurationSec = 180.0;
constexpr int kLevel1TargetScore = 60;

// 每项依次为发单时刻、菜品和有效时长（秒）。按发单时刻升序排列。
const std::vector<OrderSpec> kLevel1OrderSchedule = {
    {0.0, DishId::TomatoSoup, 90.0},
    {25.0, DishId::BakedPotato, 65.0},
    {55.0, DishId::Salad, 90.0},
    {90.0, DishId::TomatoSoup, 90.0},
    {120.0, DishId::BakedPotato, 60.0},
};

// 分隔厨房。M 为牛肉箱，两个 H 为炉子。
constexpr int kLevel2Id = 2;
const std::vector<std::string> kLevel2Tiles = {
    "###########",
    "#T.P.C.H.H#",
    "#....#....#",
    "#..W.#.B.M#",
    "#....#....#",
    "#L.A...S.X#",
    "###########",
};

constexpr GridPos kLevel2Spawn{4, 2};
constexpr Direction kLevel2InitialFacing = Direction::Up;
constexpr double kLevel2DurationSec = 150.0;
constexpr int kLevel2TargetScore = 75;

// 第 65、90 秒先移除到期订单，再发新单，避免超过三单上限。
const std::vector<OrderSpec> kLevel2OrderSchedule = {
    {0.0, DishId::BakedPotato, 65.0},
    {10.0, DishId::Steak, 80.0},
    {30.0, DishId::TomatoPotatoBeefStew, 120.0},
    {65.0, DishId::Salad, 85.0},
    {90.0, DishId::BakedPotato, 60.0},
};

bool loadLevel(int levelId, LevelConfig& out);

} // namespace kitchen
