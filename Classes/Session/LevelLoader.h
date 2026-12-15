#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

//第一关相关布局参数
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
// 发单秒数、菜品、有效秒数。最多同时存在三单。
const std::vector<OrderSpec> kLevel1OrderSchedule = {
    {0.0, DishId::TomatoSoup, 90.0},
    {25.0, DishId::BakedPotato, 65.0},
    {55.0, DishId::Salad, 90.0},
    {90.0, DishId::TomatoSoup, 90.0},
    {120.0, DishId::BakedPotato, 60.0},
};
//第二关相关布局参数 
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
// 发单秒数、菜品、有效秒数。最多同时存在三单。
const std::vector<OrderSpec> kLevel2OrderSchedule = {
    {0.0, DishId::BakedPotato, 65.0},
    {10.0, DishId::Steak, 80.0},
    {30.0, DishId::TomatoPotatoBeefStew, 120.0},
    {65.0, DishId::Salad, 85.0},
    {90.0, DishId::BakedPotato, 60.0},
};

// B 负责加载关卡配置。编号有效时填写 out 并返回 true；不存在时返回 false。
bool loadLevel(int levelId, LevelConfig& out);

} // namespace kitchen
