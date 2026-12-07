#include "HudView.h"

// TODO(C): 在 attachTo 创建一套可重复更新的文字、订单卡和反馈节点。
// render 使用 GameSnapshot 的 score、targetScore、remainingSec 和 orders。
// 订单卡以订单 ID 区分，同菜两单各自显示。配方读 OrderSnapshot::required，
// 单独的倒计时读 OrderSnapshot::remainingSec。每帧更新现有节点，别重复创建。

// TODO(C): 将 ActionCode 变成玩家能懂的提示。
// 例如 HandsFull 显示“手上已有物品”，HeatingInProgress 显示“还在加热”，
// BurntDish 显示“已烧焦”，Delivered 用 scoreDelta 显示“交付成功 +40”。
// showExpired 用订单 ID 和菜名显示一次超时反馈。总分直接用快照已有的 score。

// 首轮自验：同菜两单各占一张卡，完成一张后另一张仍在；暂停时剩余时间显示不跳动。
