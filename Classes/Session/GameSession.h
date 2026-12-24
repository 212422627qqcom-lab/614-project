#pragma once

#include "../Common/KitchenTypes.h"
#include "../Kitchen/KitchenWorld.h"
#include "OrderManager.h"
#include "RecipeBook.h"
#include "LevelLoader.h"

namespace kitchen {

// 协调一局游戏的命令、计时和结算。界面只读取快照。
class GameSession {
private:
    KitchenWorld m_world;
    RecipeBook m_recipebook;
    OrderManager m_ordermanager;
    LevelConfig m_level;
    GamePhase m_phase = GamePhase::NotStarted;
    // 从开局起累计的游戏秒数，厨房与订单共用。
    double m_totalsec;
    int m_points;
    bool if_passed = false;

public:
    // 关卡编号无效时保留当前对局。
    bool startLevel(int levelId);
    ActionResult dispatch(GameCommand command);
    // 推进一帧并返回本帧刚超时的订单。
    std::vector<OrderExpired> update(float dtSec);
    GameSnapshot snapshot() const;
};

} // namespace kitchen
