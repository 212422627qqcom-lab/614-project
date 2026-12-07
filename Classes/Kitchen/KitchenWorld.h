#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

// A 对 B 提供的厨房接口。内部可按需组织 Player 和 Station，公开签名遵守联调约定。
class KitchenWorld {
public:
    // 使用 B 提供的地图配置，清空上一局的手持物、工位和进度。
    void reset(const KitchenLayout& layout);
    ActionResult move(Direction dir);
    // B 通过这个查询识别出餐口，之后由 B 负责菜谱和订单判定。
    StationKind stationAhead() const;
    // nowSec 是 B 维护的累计游戏时间，用于记录上炉时间。
    ActionResult interact(double nowSec);
    ActionResult process();
    void update(double nowSec);
    // 读取餐盘只复制数据。B 确认订单结算成功后，才调用 consumeHeldPlate。
    bool tryGetHeldPlate(Plate& out) const;
    void consumeHeldPlate();
    KitchenSnapshot snapshot() const;
};

} // namespace kitchen
