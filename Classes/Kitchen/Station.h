#pragma once

#include "../Common/KitchenTypes.h"

namespace kitchen {

class Player;

// A 可以为不同工位实现子类。统一的 interact/process/update 接口由 KitchenWorld 调用。
class Station {
public:
    virtual ~Station();

    virtual ActionResult interact(Player& player, double nowSec) = 0;
    virtual ActionResult process();
    virtual void update(double nowSec);
    virtual StationSnapshot snapshot() const = 0;
};

} // namespace kitchen
