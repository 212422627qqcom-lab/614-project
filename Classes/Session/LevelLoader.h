#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// B 负责加载关卡配置。编号有效时填写 out 并返回 true；不存在时返回 false。
bool loadLevel(int levelId, LevelConfig& out);

} // namespace kitchen
