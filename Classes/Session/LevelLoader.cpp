#include "LevelLoader.h"

using namespace kitchen;

bool kitchen::loadLevel(int levelId, LevelConfig& out) {
    // 先填充临时配置，编号有效时再写入 out。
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
