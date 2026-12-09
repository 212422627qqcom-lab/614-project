#include "LevelLoader.h"
using namespace kitchen;
// TODO(B): 实现 loadLevel(levelId, out)，按编号提供 LevelConfig。
// 每个关卡填好 id、layout、durationSec、targetScore 和 orderSchedule。
// 这是静态关卡配置。订单列表、分数、倒计时和工位进度由开局时的各模块重新创建。
bool kitchen::loadLevel(int levelId, LevelConfig& out) {
  LevelConfig level{};
  level.id = levelId;

	switch (levelId) {
  case 1:
    level.layout.tiles = kLevel1Tiles;
    level.layout.spawn = kLevel1Spawn;
    level.layout.initialFacing = kLevel1InitialFacing;
    level.durationSec = kLevel1DurationSec;
    level.targetScore = kLevel1TargetScore;
    level.orderSchedule = kLevel1OrderSchedule;
    break;
  case 2:
  
level.layout.tiles = kLevel2Tiles;
    level.layout.spawn = kLevel2Spawn;
    level.layout.initialFacing = kLevel2InitialFacing;
    level.durationSec = kLevel2DurationSec;
    level.targetScore = kLevel2TargetScore;
    level.orderSchedule = kLevel2OrderSchedule;
    break;
  default:
    return false;
  }
  out = level;
  return true;
}

// TODO(B): 首轮先提供关卡 1，保证可以按连贯路线完成一份番茄汤。
// 地图应有番茄箱 T、切配台 C、炉子 H、盘架 B、装盘台 A 和出餐口 S。
// 在第 0 秒发一张番茄汤订单，给联调留出足够完成整条路径的时间，再按试玩调数值。
// 关卡 2 后续补齐。工位布局或订单组合要和关卡 1 有可感知的差异。

// TODO(B): 填地图和出单计划时检查以下约定。
// 地图每行等长。左上角是 {0, 0}，行往下、列往右，出生格用 '.'，位置单独填 spawn。
// 出生点要在范围内，必须使用的工位需要有可以到达的相邻地面格。工位字符沿用接口约定。
// 时间单位全是秒。计划按 spawnAtSec 从小到大排，出单时间早于关卡结束，lifetimeSec 为正。
// 未定义的编号返回 false，不把另一张地图当成成功结果。
