#include "GameSession.h"

namespace kitchen {

bool GameSession::startLevel(int levelId) {
    if (loadLevel(levelId, m_level)) {
        m_world.reset(m_level.layout);
        m_totalsec = 0.0;
        m_points = 0;
        if_passed = false;
        m_ordermanager.reset(m_level);
        // 开局立即发出第 0 秒的订单，首帧绘制时就能看到。
        m_ordermanager.update(0.0);
        m_phase = GamePhase::Playing;
        return true;
    } else {
        return false;
    }
}

ActionResult GameSession::dispatch(GameCommand command) {
    switch (command) {
        case GameCommand::Pause:
            if (m_phase == GamePhase::Playing) {
                m_phase = GamePhase::Paused;
                return ActionResult{ActionCode::Ok, 0};
            } else {
                return ActionResult{ActionCode::InvalidPhase, 0};
            }
            break;
        case GameCommand::Resume:
            if (m_phase == GamePhase::Paused) {
                m_phase = GamePhase::Playing;
                return ActionResult{ActionCode::Ok, 0};
            } else {
                return ActionResult{ActionCode::InvalidPhase, 0};
            }
            break;
        case GameCommand::Restart:
            if (m_phase == GamePhase::NotStarted || !startLevel(m_level.id)) {
                return {ActionCode::InvalidPhase, 0};
            }
            return ActionResult{ActionCode::Ok, 0};
            break;
        case GameCommand::Interact:
            if (m_phase == GamePhase::Playing) {
                if (m_world.stationAhead() != StationKind::Serve) {
                    return m_world.interact(m_totalsec);
                } else {
                    Plate m_plate;
                    DishId now_dish;
                    int m_orderid;
                    // 先读取盘子副本。判菜和订单结算都成功后才消耗手中的盘子。
                    if (m_world.tryGetHeldPlate(m_plate)) {
                        if (m_recipebook.match(m_plate, now_dish)) {
                            m_orderid = m_ordermanager.findOldestActive(now_dish, m_totalsec);
                            if (m_orderid == 0 ||
                                (m_ordermanager.complete(m_orderid, m_totalsec) == 0) &&
                                    m_orderid > 0) {
                                return ActionResult{ActionCode::NoActiveOrder, 0};
                            }

                            m_world.consumeHeldPlate();
                            m_points += m_recipebook.points(now_dish);
                            return ActionResult{ActionCode::Delivered,
                                                m_recipebook.points(now_dish)};
                        } else {
                            // 匹配失败时单独提示烧焦，便于玩家区分失败原因。
                            for (const Ingredient& current : m_plate.ingredients) {
                                if (current.state == FoodState::Burnt) {
                                    return ActionResult{ActionCode::BurntDish, 0};
                                }
                            }
                            return ActionResult{ActionCode::WrongRecipe, 0};
                        }
                    } else {
                        return ActionResult{ActionCode::NeedPlate, 0};
                    }
                }
            } else {
                return ActionResult{ActionCode::NotPlaying, 0};
            }
            break;
        case GameCommand::Process:
            if (m_phase == GamePhase::Playing) {
                return m_world.process();
            } else {
                return ActionResult{ActionCode::NotPlaying, 0};
            }
        case GameCommand::MoveUp:
            if (m_phase != GamePhase::Playing) {
                return {ActionCode::NotPlaying, 0};
            }
            return m_world.move(Direction::Up);
        case GameCommand::MoveDown:
            if (m_phase != GamePhase::Playing) {
                return {ActionCode::NotPlaying, 0};
            }
            return m_world.move(Direction::Down);
        case GameCommand::MoveLeft:
            if (m_phase != GamePhase::Playing) {
                return {ActionCode::NotPlaying, 0};
            }
            return m_world.move(Direction::Left);
        case GameCommand::MoveRight:
            if (m_phase != GamePhase::Playing) {
                return {ActionCode::NotPlaying, 0};
            }
            return m_world.move(Direction::Right);
    }
    return {ActionCode::InvalidPhase, 0};
}

std::vector<OrderExpired> GameSession::update(float dtSec) {
    if (m_phase != GamePhase::Playing) {
        return {};
    }

    // 只有 Playing 状态推进时钟，暂停期间炉子和订单一起冻结。
    m_totalsec += dtSec;
    m_world.update(m_totalsec);
    auto expired = m_ordermanager.update(m_totalsec);
    if (m_totalsec >= m_level.durationSec) {
        m_phase = GamePhase::Finished;
        if_passed = (m_points >= m_level.targetScore);
    }
    return expired;
}

GameSnapshot GameSession::snapshot() const {
    GameSnapshot result{};
    result.phase = m_phase;
    // 首次开局前尚无有效关卡，只返回阶段信息。
    if (m_phase == GamePhase::NotStarted) {
        return result;
    }

    result.levelId = m_level.id;
    result.layout = m_level.layout;
    result.kitchen = m_world.snapshot();
    result.orders = m_ordermanager.snapshot(m_totalsec, m_recipebook);
    result.score = m_points;
    result.targetScore = m_level.targetScore;
    result.remainingSec = std::max(0.0, m_level.durationSec - m_totalsec);
    result.passed = if_passed;
    return result;
}

} // namespace kitchen
