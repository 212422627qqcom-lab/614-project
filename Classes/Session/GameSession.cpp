#include "GameSession.h"

// TODO(B): 在 GameSession.h 里补整局所需的私有成员。
// 建议保存 KitchenWorld、RecipeBook、OrderManager、当前 LevelConfig、累计游戏时间、
// 分数、GamePhase 和结算结果。这里唯一的游戏时钟供炉子、订单和关卡倒计时共用。

// TODO(B): 实现 startLevel(levelId)。
// 先调用 loadLevel，成功后用新布局重置 A 的厨房，重置订单、分数、累计时间和结果。
// 订单重置后调用 OrderManager::update(0.0) 发出首单，进入 Playing。关卡不存在返回 false。

// TODO(B): 实现 dispatch(command) 的状态切换与命令路由。
// Pause 只在 Playing 生效，Resume 只在 Paused 生效，状态不符用 InvalidPhase。
// Restart 从已选关卡的初始配置重开。非 Playing 时，移动、交互和切配返回 NotPlaying。
// 四种 Move 命令转成 Direction 交给 A；Process 调用 A 的 process()。
// Interact 先看 stationAhead()，面前不是 Serve 时调用 A 的 interact(累计游戏时间)。

// TODO(B): 处理在 Serve 面前按 Interact 的出餐分支。
// 1. tryGetHeldPlate 失败返回 NeedPlate。读取餐盘时手里仍端着原盘。
// 2. 盘中有烧焦食材返回 BurntDish；菜谱不匹配返回 WrongRecipe。
// 3. 查最早的有效同菜订单，找不到或 complete() 失败返回 NoActiveOrder。
// 4. complete() 成功后才 consumeHeldPlate()、增加该菜的分数，返回 Delivered 和得分。
// 错菜、错单和过期单不能清盘或加分。成功后再按一次 E，也不能重复得分。

// TODO(B): 实现 update(dtSec)。
// dtSec 是这一帧经过的秒数。只在 Playing 时推进时间，传累计秒数给 A 和 OrderManager。
// 返回本帧的超时订单，供 C 显示一次反馈。暂停或结算时不推进，返回空的通知列表。
// 倒计时到 0 时进入 Finished，按 score >= targetScore 记录是否达标。

// TODO(B): 实现 snapshot()。
// 将当前关卡布局、A 的 KitchenSnapshot、订单快照、分数和时间组合为 GameSnapshot。
// snapshot 在暂停、结算和未开局时也可读取。该方法只打包状态，不改变游戏规则。

// 首轮联调：从第 0 秒订单开始，端一盘煮熟番茄到出餐口，确认盘和订单各消失一次，
// 分数加 40。补齐整局流程后，再验证暂停时三类计时停止、重开时手持物和分数归零。
