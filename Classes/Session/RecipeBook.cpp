#include "RecipeBook.h"

// TODO(B): 先做番茄汤判定，再补齐其余两道菜。
// 配方约定：
//   TomatoSoup   = Tomato + Cooked，1 份，40 分。
//   Salad        = Tomato + Chopped 和 Lettuce + Chopped，各 1 份，20 分。
//   BakedPotato  = Potato + Cooked，1 份，30 分。
// 用同一份配方配置回答 match、points 和 required，避免界面显示的配方与实际判定不同。

// TODO(B): 实现 RecipeBook::match。
// 先比较整盘食材总数，再按“食材种类 + 加工状态”核对各自出现的次数。
// 例如切番茄和切生菜先放哪个都能匹配；两份切番茄不能顶替一份切生菜。
// 空盘、缺料、多料、状态不符和烧焦食材都不能匹配。成功时写 outDish，再返回 true。
// 判定只读餐盘。提示“已烧焦”以及是否收盘，由 GameSession 在交付时处理。

// TODO(B): 实现 RecipeBook::points / RecipeBook::required。
// points 按已明确的菜名返回基础分；required 返回配方中的食材副本，供订单卡显示。
// 这两个查询不发单、不计分，也不依赖界面或游戏时间。

// 首轮自验：煮番茄单份匹配 TomatoSoup 且基础分是 40；生番茄、烧焦番茄和双份
// 煮番茄都不能匹配。补齐沙拉后，交换两份食材的装盘顺序，结果应一致。
