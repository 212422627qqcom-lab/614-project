#include "GameSession.h"
// 首轮联调：从第 0
// 秒订单开始，端一盘煮熟番茄到出餐口，确认盘和订单各消失一次， 分数加
// 40。补齐整局流程后，再验证暂停时三类计时停止、重开时手持物和分数归零。



// TODO(B): 在 GameSession.h 里补整局所需的私有成员。
// 建议保存 KitchenWorld、RecipeBook、OrderManager、当前
// LevelConfig、累计游戏时间、 分数、GamePhase
// 和结算结果。这里唯一的游戏时钟供炉子、订单和关卡倒计时共用。
namespace kitchen {
// TODO(B): 实现 startLevel(levelId)。
// 先调用 loadLevel，成功后用新布局重置 A
// 的厨房，重置订单、分数、累计时间和结果。 订单重置后调用
// OrderManager::update(0.0) 发出首单，进入 Playing。关卡不存在返回 false。
	bool GameSession::startLevel(int levelId) { 
		
          if (loadLevel(levelId, m_level)) {
            m_world.reset(m_level.layout);
            m_totalsec = 0.0;
            m_points = 0;
            if_passed = false;
            m_ordermanager.reset(m_level);
            m_ordermanager.update(0.0);
            m_phase = GamePhase::Playing;
            return true;
          } else {
            return false;
          }
       

    }
        // TODO(B): 实现 dispatch(command) 的状态切换与命令路由。
        // Pause 只在 Playing 生效，Resume 只在 Paused 生效，状态不符用
        // InvalidPhase。 Restart 从已选关卡的初始配置重开。非 Playing
        // 时，移动、交互和切配返回 NotPlaying。 四种 Move 命令转成 Direction
        // 交给 A；Process 调用 A 的 process()。 Interact 先看
        // stationAhead()，面前不是 Serve 时调用 A 的 interact(累计游戏时间)。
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
          // TODO(B): 处理在 Serve 面前按 Interact 的出餐分支。
          // 1. tryGetHeldPlate 失败返回 NeedPlate。读取餐盘时手里仍端着原盘。
          // 2. 盘中有烧焦食材返回 BurntDish；菜谱不匹配返回 WrongRecipe。
          // 3. 查最早的有效同菜订单，找不到或 complete() 失败返回
          // NoActiveOrder。
          // 4. complete() 成功后才 consumeHeldPlate()、增加该菜的分数，返回
          // Delivered 和得分。 错菜、错单和过期单不能清盘或加分。成功后再按一次
          // E，也不能重复得分。
        case GameCommand::Interact:
          if (m_phase == GamePhase::Playing) {
            if (m_world.stationAhead() != StationKind::Serve) {
              return m_world.interact(m_totalsec);
            } else {
              Plate m_plate;
              DishId now_dish;
              int m_orderid;
              if (m_world.tryGetHeldPlate(m_plate)) //判断是否有盘子
              {

                
                  if (m_recipebook.match(m_plate, now_dish)){
                  
                         m_orderid =
                         m_ordermanager.findOldestActive(now_dish, m_totalsec);
                         if (m_orderid == 0 ||
                                (m_ordermanager.complete(m_orderid, m_totalsec) == 0) &&
                                 m_orderid > 0)//若没有订单
                            {
                            return ActionResult{ActionCode::NoActiveOrder, 0};
                            }
                         m_world.consumeHeldPlate();

                            m_points += m_recipebook.points(now_dish);
                            
                    
         
                    return ActionResult{ActionCode::Delivered,
                                        m_recipebook.points(now_dish)};
                  } else {
                      //找不到菜谱 
                    for (const Ingredient& current : m_plate.ingredients)//检查是否烧焦
                    {
                      if (current.state == FoodState::Burnt) {
                        return ActionResult{ActionCode::BurntDish, 0};
                      }
                    } 
                        return ActionResult{ActionCode::WrongRecipe, 0};
                   
                  }
              } else {
                  //没盘子
                return ActionResult{ActionCode::NeedPlate, 0};
              
              }

            
            }
 
                            

            }else {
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
    // TODO(B): 实现 update(dtSec)。
    // dtSec 是这一帧经过的秒数。只在 Playing 时推进时间，传累计秒数给 A 和
    // OrderManager。 返回本帧的超时订单，供 C
    // 显示一次反馈。暂停或结算时不推进，返回空的通知列表。 倒计时到 0 时进入
    // Finished，按 score >= targetScore 记录是否达标。
    std::vector<OrderExpired> GameSession::update(float dtSec) {
      if (m_phase != GamePhase::Playing) {
        return {};
      }
      m_totalsec += dtSec;
      m_world.update(m_totalsec);
      auto expired = m_ordermanager.update(m_totalsec);

      if (m_totalsec >= m_level.durationSec) {
        m_phase = GamePhase::Finished;
        if_passed = (m_points >= m_level.targetScore);
      }

      return expired;
    }
    // TODO(B): 实现 snapshot()。
    // 将当前关卡布局、A 的 KitchenSnapshot、订单快照、分数和时间组合为
    // GameSnapshot。 snapshot
    // 在暂停、结算和未开局时也可读取。该方法只打包状态，不改变游戏规则。

  
    GameSnapshot GameSession::snapshot() const { 
        GameSnapshot result{};
      result.phase = m_phase;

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
	


}










