#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// A 的内部玩家对象。保存行列、朝向和手持物。由 KitchenWorld 负责调用。
class Player {
public:
    void reset(GridPos spawn, Direction initialFacing);
    GridPos position() const;
    Direction facing() const;
    const ItemSnapshot& heldItem() const;

    // 这些方法只更新玩家状态，调用前由厨房检查碰撞和交互条件。
    void setPosition(GridPos pos);
    void setFacing(Direction direction);
    void setHeldItem(const ItemSnapshot& item);
    void clearHeldItem();
};

} // namespace kitchen
