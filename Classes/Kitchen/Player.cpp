#include "Player.h"

// DONE(A): 在 Player.h 补私有字段，至少保存位置、朝向和一个手持物槽。
// reset 初始化出生点和朝向，并把手持物重置为 ItemKind::None。
// position、facing 和 heldItem 只读。绘制角色时由 KitchenWorld 复制到快照。
namespace kitchen {

    void Player::reset(GridPos spawn, Direction initialFacing) {
        pos_ = spawn;
        facing_ = initialFacing;
        // 聚合值初始化：kind 回到 None，ingredient 和 plate 同时归零。
        held_ = ItemSnapshot{};
    }

// DONE(A): 实现设置位置、朝向、放进手持槽以及清空手持槽的方法。
// 手持槽只能是空、一个食材或一只盘子。几份食材装进同一个盘子仍算一件物品。
// 取料或交换前，先由 KitchenWorld 和工位验证条件。不要让失败的操作覆盖手持物。
//
// 这组方法不做任何条件判断：Player 是纯状态容器，"手能不能取"这类规则
// 全部收敛在 Station 里，避免同一条规则在两个类里各写一份、改的时候漏一处。
    GridPos Player::position() const { return pos_; }

    Direction Player::facing() const { return facing_; }

    const ItemSnapshot& Player::heldItem() const { return held_; }

    void Player::setPosition(GridPos pos) { pos_ = pos; }

    void Player::setFacing(Direction direction) { facing_ = direction; }

    void Player::setHeldItem(const ItemSnapshot& item) { held_ = item; }

    void Player::clearHeldItem() { held_ = ItemSnapshot{}; }

} // namespace kitchen
// 首轮自验：撞墙转向时位置不变；手里有物时再取料，原物品仍在手上；重开后空手。
