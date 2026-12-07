#include "Player.h"

// TODO(A): 在 Player.h 补私有字段，至少保存位置、朝向和一个手持物槽。
// reset 初始化出生点和朝向，并把手持物重置为 ItemKind::None。
// position、facing 和 heldItem 只读。绘制角色时由 KitchenWorld 复制到快照。

// TODO(A): 实现设置位置、朝向、放进手持槽以及清空手持槽的方法。
// 手持槽只能是空、一个食材或一只盘子。几份食材装进同一个盘子仍算一件物品。
// 取料或交换前，先由 KitchenWorld 和工位验证条件。不要让失败的操作覆盖手持物。

// 首轮自验：撞墙转向时位置不变；手里有物时再取料，原物品仍在手上；重开后空手。
