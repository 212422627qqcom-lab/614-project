#pragma once

#include <memory>

#include "../Common/KitchenTypes.h"

namespace kitchen {

    class Player;

    // 切配台切到第几下算完成；炉子第几秒变熟、第几秒烧焦。
    // 三个阈值集中在这里，规则调整时只改一处。
    constexpr int kCutStepsToFinish = 3;
    constexpr double kStoveReadySec = 5.0;
    constexpr double kStoveBurntSec = 8.0;

    // 函数重载：取料箱只需要"某种食材的生货"，需要指定加工状态的调用方用两参数版本。
    // 好处是构造手持物不必每次手写 {kind, ingredient, plate} 三个字段，
    // 也就不会漏掉 kind（漏了就会让快照读错成员）。
    ItemSnapshot makeIngredient(FoodType type);
    ItemSnapshot makeIngredient(FoodType type, FoodState state);
    ItemSnapshot makePlate();

    // A 可以为不同工位实现子类。统一的 interact/process/update 接口由 KitchenWorld 调用。
    class Station {
    public:
        Station(GridPos pos, StationKind kind);
        virtual ~Station();

        virtual ActionResult interact(Player& player, double nowSec) = 0;
        virtual ActionResult process();
        virtual void update(double nowSec);
        virtual StationSnapshot snapshot() const = 0;

        // 只读访问器：测试和调试时用来确认"这个工位到底在哪、是什么"。
        GridPos position() const;
        StationKind kind() const;

    protected:
        // 两个"调用前条件已经满足"的原子传输：只搬状态，不做任何检查。
        // 子类的顺序必须是"先判断、再调用它们"，这样任何失败分支都还没动过状态，
        // 自然满足"放置失败不吞物品"的验收要求。
        void putDownFrom(Player& player);
        void pickUpTo(Player& player);

        // 统一组装快照，避免七个子类各写一遍同样九个字段。
        StationSnapshot buildSnapshot(int cut_steps, HeatPhase phase, double elapsed) const;

        GridPos pos_;
        StationKind kind_;
        ItemSnapshot content_{};  // 台面槽位；盘也放在这里（content_.kind == ItemKind::Plate）
    };

    // 取料箱（番茄 / 生菜 / 土豆 / 牛肉）和盘架：无限供应，不占用台面槽位。
    class SupplyStation final : public Station {
    public:
        SupplyStation(GridPos pos, StationKind kind, const ItemSnapshot& supply);
        ActionResult interact(Player& player, double nowSec) override;
        StationSnapshot snapshot() const override;

    private:
        ItemSnapshot supply_{};  // 每次给出什么（一份生食材，或一只空盘）
    };

    // 普通台面：只有一个槽位，空手取、手持放。
    class CounterStation final : public Station {
    public:
        explicit CounterStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        StationSnapshot snapshot() const override;
    };

    // 切配台：只收可切的生食材（番茄 / 生菜 / 土豆），切三下变 Chopped，进度留在台面上。
    class CuttingStation final : public Station {
    public:
        explicit CuttingStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        ActionResult process() override;
        StationSnapshot snapshot() const override;

    private:
        int cut_steps_ = 0;  // 0~3，到 3 封顶
    };

    // 炉子：只收 kCookableRules 登记的组合（切好的番茄、生土豆、生牛肉），5 秒熟、8 秒烧焦。
    class StoveStation final : public Station {
    public:
        explicit StoveStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        void update(double nowSec) override;
        StationSnapshot snapshot() const override;

    private:
        HeatPhase heat_phase_ = HeatPhase::None;
        double placed_at_sec_ = 0.0;    // 上炉那一刻的外部累计秒数
        double heat_elapsed_sec_ = 0.0; // 最近一次算出的已加热秒数（快照要用）
    };

    // 装盘台：先放盘，手持食材才能往盘里加一份；空手取走整盘。
    class PlatingStation final : public Station {
    public:
        explicit PlatingStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        StationSnapshot snapshot() const override;
    };

    // 垃圾桶：销毁手里的东西。
    class TrashStation final : public Station {
    public:
        explicit TrashStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        StationSnapshot snapshot() const override;
    };

    // 出餐口：只作为地图工位存在，判菜、收盘和得分都由 B 协调。
    class ServeStation final : public Station {
    public:
        explicit ServeStation(GridPos pos);
        ActionResult interact(Player& player, double nowSec) override;
        StationSnapshot snapshot() const override;
    };

    // 按地图字符生成对应工位；'#'、'.' 和不认识的字符返回 nullptr。
    std::unique_ptr<Station> makeStation(GridPos pos, char symbol);

} // namespace kitchen