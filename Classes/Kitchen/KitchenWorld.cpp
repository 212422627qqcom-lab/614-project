#include "KitchenWorld.h"

// TODO(A): KitchenWorld 保存当前地图、玩家和工位。B 只通过 KitchenWorld.h 的公开接口
// 操作厨房。Player 和 Station 是内部实现，厨房的头文件保持普通 C++。

// TODO(A): 实现 reset(layout)、move(dir) 和 stationAhead()。
// 开局按地图字符创建各类工位，玩家回到 spawn 和 initialFacing，手持物及工位进度清空。
// move 先更新朝向，再判断相邻格是否可走。越界、墙和工位都阻挡移动，返回 Blocked。
// stationAhead 只查询朝向相邻的格子。空地、墙、越界返回 None，出餐口返回 Serve。
// 统一复用“根据位置和朝向求相邻格”的逻辑，避免移动和交互用不同的行列约定。

// TODO(A): 实现 interact(nowSec)、process() 和 update(nowSec)。
// interact 找面前工位，并由工位决定取放、装盘或丢弃。没有工位时返回 NoStation。
// process 将空格操作转给面前的切配台。成功切一下时返回 CutProgress 或 CutReady。
// update 把 B 给出的累计游戏秒数传给炉子等需要计时的工位。厨房无需再维护一份时钟。

// TODO(A): 实现 tryGetHeldPlate(out)、consumeHeldPlate() 和 snapshot()。
// tryGetHeldPlate 只复制盘里的内容，成功读取后玩家还拿着原盘。
// B 完成订单之后才调用 consumeHeldPlate；A 不删订单、不计算分数。
// snapshot 汇总玩家行列、朝向、手持物和每个工位状态。C 最终由 B 的快照读取这些数据。

// 首轮自验：在小地图上撞墙时只转向，走到工位旁能正确交互。从取番茄做到装盘，
// 确认 B 能读到一盘 Cooked 番茄。读取餐盘不清空手，收盘调用才会清空。
