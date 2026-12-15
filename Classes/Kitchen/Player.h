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

    private:
        // 手持槽只有三种合法取值：None / 一件食材 / 一只盘。
        // held_ 用 {} 值初始化，保证 kind 一定是 ItemKind::None，
        // 否则未初始化的枚举会被快照当成有效种类，让 C 去读错的成员。
        GridPos pos_{ 0, 0 };
        Direction facing_ = Direction::Up;
        ItemSnapshot held_{};
    };

} // namespace kitchen