#include "KitchenWorld.h"

// DONE(A): KitchenWorld 保存当前地图、玩家和工位。B 只通过 KitchenWorld.h 的公开接口
// 操作厨房。Player 和 Station 是内部实现，厨房的头文件保持普通 C++。
namespace kitchen {

	namespace {

		constexpr char kWallSymbol = '#';

	} // namespace
// DONE(A): 实现 reset(layout)、move(dir) 和 stationAhead()。
// 开局按地图字符创建各类工位，玩家回到 spawn 和 initialFacing，手持物及工位进度清空。
// move 先更新朝向，再判断相邻格是否可走。越界、墙和工位都阻挡移动，返回 Blocked。
// stationAhead 只查询朝向相邻的格子。空地、墙、越界返回 None，出餐口返回 Serve。
// 统一复用“根据位置和朝向求相邻格”的逻辑，避免移动和交互用不同的行列约定。
    void KitchenWorld::reset(const KitchenLayout& layout) {
        rows_ = static_cast<int>(layout.tiles.size());
        cols_ = rows_ > 0 ? static_cast<int>(layout.tiles[0].size()) : 0;

        // 清空上一局：unique_ptr 容器一清，所有工位对象自动析构。
        stations_.clear();
        index_.clear();
        tiles_ = layout.tiles;

        for (int row = 0; row < rows_; ++row) {
            for (int col = 0; col < static_cast<int>(layout.tiles[row].size()); ++col) {
                const GridPos pos{ row, col };
                std::unique_ptr<Station> station = makeStation(pos, layout.tiles[row][col]);
                if (station == nullptr) continue;  // 墙和地面不生成工位

                // 先登记下标再 push，此时 size() 正好是它将要拿到的下标。
                index_[encode(pos, cols_)] = stations_.size();
                stations_.push_back(std::move(station));
            }
        }

        // spawn 那一格在地图里是 '.'，不会被当成工位，所以玩家不会撞到自己。
        player_.reset(layout.spawn, layout.initialFacing);
    }

    ActionResult KitchenWorld::move(Direction dir) {
        // 先转向：被挡住时位置不变，但朝向必须更新，这是验收清单的硬要求。
        player_.setFacing(dir);

        const GridPos next = neighbor(player_.position(), dir);
        if (!isWalkable(next)) {
            return ActionResult{ ActionCode::Blocked, 0 };
        }
        player_.setPosition(next);
        return ActionResult{ ActionCode::Ok, 0 };
    }

    StationKind KitchenWorld::stationAhead() const {
        return kindAt(neighbor(player_.position(), player_.facing()));
    }

// DONE(A): 实现 interact(nowSec)、process() 和 update(nowSec)。
// interact 找面前工位，并由工位决定取放、装盘或丢弃。没有工位时返回 NoStation。
// process 将空格操作转给面前的切配台。成功切一下时返回 CutProgress 或 CutReady。
// update 把 B 给出的累计游戏秒数传给炉子等需要计时的工位。厨房无需再维护一份时钟。
    ActionResult KitchenWorld::interact(double nowSec) {
        Station* station = aheadStation();
        if (station == nullptr) {
            return ActionResult{ ActionCode::NoStation, 0 };
        }
        // 出餐口也会走到这里，但 B 会先识别 Serve 并自己处理，A 只返回一个无害的 Ok。
        return station->interact(player_, nowSec);
    }

    ActionResult KitchenWorld::process() {
        Station* station = aheadStation();
        if (station == nullptr) {
            return ActionResult{ ActionCode::NoStation, 0 };
        }
        return station->process();
    }

    void KitchenWorld::update(double nowSec) {
        // 厨房不判断相位，也不自己累加时间，全部转发给需要计时的工位。
        for (const auto& station : stations_) {
            station->update(nowSec);
        }
    }

// DONE(A): 实现 tryGetHeldPlate(out)、consumeHeldPlate() 和 snapshot()。
// tryGetHeldPlate 只复制盘里的内容，成功读取后玩家还拿着原盘。
// B 完成订单之后才调用 consumeHeldPlate；A 不删订单、不计算分数。
// snapshot 汇总玩家行列、朝向、手持物和每个工位状态。C 最终由 B 的快照读取这些数据。
    bool KitchenWorld::tryGetHeldPlate(Plate& out) const {
        const ItemSnapshot& held = player_.heldItem();
        if (held.kind != ItemKind::Plate) {
            return false;  // 手空，或者手里是一份食材
        }
        // 只复制，不清手：B 判菜失败时盘必须还在玩家手上，
        // 清手只能由 consumeHeldPlate 在结算成功之后完成。
        out = held.plate;
        return true;
    }

    void KitchenWorld::consumeHeldPlate() { player_.clearHeldItem(); }

    KitchenSnapshot KitchenWorld::snapshot() const {
        KitchenSnapshot result{};
        result.playerPos = player_.position();
        result.facing = player_.facing();
        result.heldItem = player_.heldItem();

        result.stations.reserve(stations_.size());
        for (const auto& station : stations_) {
            // snapshot() 是值拷贝，C 每帧都拿一份独立的数据去画。
            result.stations.push_back(station->snapshot());
        }
        return result;
    }

    int KitchenWorld::encode(GridPos pos, int cols) { return pos.row * cols + pos.col; }

    GridPos KitchenWorld::neighbor(GridPos pos, Direction dir) {
        // 约定：行号向下增大，列号向右增大。
        switch (dir) {
        case Direction::Up:
            return GridPos{ pos.row - 1, pos.col };
        case Direction::Down:
            return GridPos{ pos.row + 1, pos.col };
        case Direction::Left:
            return GridPos{ pos.row, pos.col - 1 };
        case Direction::Right:
            return GridPos{ pos.row, pos.col + 1 };
        }
        return pos;  // 枚举已穷举，这行只是让编译器不再抱怨缺少返回值
    }

    bool KitchenWorld::inBounds(GridPos pos) const {
        return pos.row >= 0 && pos.row < rows_ && pos.col >= 0 && pos.col < cols_;
    }

    Station* KitchenWorld::stationAt(GridPos pos) {
        if (!inBounds(pos)) return nullptr;
        const auto it = index_.find(encode(pos, cols_));
        if (it == index_.end()) return nullptr;
        return stations_[it->second].get();
    }

    const Station* KitchenWorld::stationAt(GridPos pos) const {
        if (!inBounds(pos)) return nullptr;
        const auto it = index_.find(encode(pos, cols_));
        if (it == index_.end()) return nullptr;
        return stations_[it->second].get();
    }

    StationKind KitchenWorld::kindAt(GridPos pos) const {
        const Station* station = stationAt(pos);
        return station == nullptr ? StationKind::None : station->kind();
    }

    bool KitchenWorld::isWalkable(GridPos pos) const {
        if (!inBounds(pos)) return false;                                  // 越界
        if (tiles_[pos.row][pos.col] == kWallSymbol) return false;          // 墙
        return stationAt(pos) == nullptr;                                   // 工位格也挡人
    }

    GridPos KitchenWorld::aheadPos() const {
        return neighbor(player_.position(), player_.facing());
    }

    Station* KitchenWorld::aheadStation() { return stationAt(aheadPos()); }

} // namespace kitchen

// 首轮自验：在小地图上撞墙时只转向，走到工位旁能正确交互。从取番茄做到装盘，
// 确认 B 能读到一盘 Cooked 番茄。读取餐盘不清空手，收盘调用才会清空。
