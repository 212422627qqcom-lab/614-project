#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../Common/KitchenTypes.h"
#include "Player.h"
#include "Station.h"

namespace kitchen {

    // 运算符重载：坐标相等判断在碰撞、查找、快照比对和测试里出现十几次，
    // 收敛到一处可以保证所有地方用的都是同一套"行列同时相等"的语义。
    inline bool operator==(const GridPos& lhs, const GridPos& rhs) {
        return lhs.row == rhs.row && lhs.col == rhs.col;
    }

    inline bool operator!=(const GridPos& lhs, const GridPos& rhs) { return !(lhs == rhs); }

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

    private:
        // 行列编码成整数，作为索引表的键。地图很小，这个编码已经够用，
        // 关键是让"某一格有没有工位"从线性扫描降到 O(1)。
        static int encode(GridPos pos, int cols);
        // 全模块唯一的"由位置和朝向求相邻格"实现：移动判定和面前工位判定共用它，
        // 避免两处各写一套行列约定，出现"看得见灶台却按 E 没反应"的问题。
        static GridPos neighbor(GridPos pos, Direction dir);

        bool inBounds(GridPos pos) const;
        Station* stationAt(GridPos pos);
        const Station* stationAt(GridPos pos) const;
        StationKind kindAt(GridPos pos) const;
        bool isWalkable(GridPos pos) const;

        GridPos aheadPos() const;
        Station* aheadStation();

        Player player_;
        // 多态对象不能按值存（会对象切片），因此用 unique_ptr 持有；
        // reset() 每局都会清空这个容器，靠智能指针自动析构，不需要手写 delete。
        std::vector<std::unique_ptr<Station>> stations_;
        std::unordered_map<int, std::size_t> index_;  // 编码后的坐标 → stations_ 下标
        std::vector<std::string> tiles_;              // 地图副本，用来判断墙和地面
        int rows_ = 0;
        int cols_ = 0;
    };

} // namespace kitchen

