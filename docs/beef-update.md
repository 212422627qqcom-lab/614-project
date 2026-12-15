# 限时餐厅｜牛肉与双菜品更新清单

**状态：待开发，供三人分工和验收使用。** 本次新增牛肉、牛排、番茄土豆牛腩。建议沿用现有炉子，牛腩的三种食材分别加热后装盘。本轮不增加炖锅、按键或其他菜品。以下标识符、分值和第二关安排为建议，三人确认后统一使用。

## 1. 先对齐菜谱

| 菜品 | DishId | 一盘所需食材（各 1 份） | 分数 |
|---|---|---|---:|
| 番茄汤 | TomatoSoup | 熟番茄 | 40 |
| 田园沙拉 | Salad | 切好的番茄、切好的生菜 | 20 |
| 烤土豆 | BakedPotato | 熟土豆 | 30 |
| 牛排（新增） | Steak | 熟牛肉 | 45 |
| 番茄土豆牛腩（新增） | TomatoPotatoBeefStew | 熟番茄、熟土豆、熟牛肉 | 80 |

- 牛肉和土豆直接加热。番茄先切 3 次再加热。炉子从放入起满 5 秒熟，满 8 秒烧焦。
- 装盘顺序不限，种类、数量、状态必须完全一致。只装熟牛肉时匹配牛排，交付时仍须有对应有效订单。
- 地图字符 `M` → `StationKind::BeefBox` → `FoodType::Beef`，取出时为 `FoodState::Raw`，加热完成为 `FoodState::Cooked`。

## 2. 按负责人修改

### B｜先提交公共类型，再做菜谱与第二关

- [ ] [KitchenTypes.h](../Classes/Common/KitchenTypes.h) 在 FoodType、StationKind、DishId 末尾分别追加 Beef、BeefBox 和两个新菜品 ID。保留已有枚举值，通知 A、C 同步。
- [ ] [RecipeBook.cpp](../Classes/Session/RecipeBook.cpp) 在 recipes 表中按上表添加两项，更新菜谱注释。复用 match 和 required，验证分数查询及三份食材的匹配。
- [ ] [LevelLoader.h](../Classes/Session/LevelLoader.h) 按第 3 节修改第二关。第一关保持原样。
- [ ] 用真实 GameSession 验证订单、交菜与计分。预计无需修改 GameSession、OrderManager 或 LevelLoader.cpp。

### A｜牛肉箱与加工

- [ ] [Station.cpp](../Classes/Kitchen/Station.cpp) 在 makeStation 中参照 P 增加 M，复用 SupplyStation 供应生牛肉。手满时取料失败，手中物品保持原样。
- [ ] 在 StoveStation::interact 中允许生牛肉，沿用现有加热计时，保留番茄和土豆的接收条件。
- [ ] 建议切菜台拒绝生牛肉并保留手中物品，避免产生没有用途的切配牛肉。同步更新 [Station.h](../Classes/Kitchen/Station.h) 和实现中的说明。
- [ ] 验证 PlatingStation 可连续装入三份食材。当前使用 push_back 追加，先测试，无需为牛腩单独写装盘逻辑。KitchenWorld 已通过 makeStation 生成工位。

### C｜厨房画面、订单卡和说明

- [ ] [GameScene.cpp](../Classes/Scenes/GameScene.cpp) 在 stationColor、stationShortName、ingredientColor 中补齐牛肉箱和牛肉的颜色、名称。检查手持、台面和加热时的显示。联调使用真实 GameSession。
- [ ] [HudView.cpp](../Classes/UI/HudView.cpp) 在 dishName 增加两个中文菜名，foodName 增加“牛肉”。确认三张订单并排时，长菜名、三份配料和倒计时都能看清。
- [ ] [MenuScenes.cpp](../Classes/Scenes/MenuScenes.cpp) 更新 helpText（当前第 94–104 行）和第二关按钮文案（约第 157 行）。当前帮助文字手写分数，修改后与 B 的数据逐项核对，检查新增两行后是否遮挡按钮。

建议帮助文字：

> 牛排（45分）：生牛肉直接加热后装盘。  
> 番茄土豆牛腩（80分）：番茄切配后加热，土豆和牛肉分别直接加热，三份熟食材装入同一盘。

## 3. 第二关配置建议

保持 7 行 × 11 列、出生点 {4, 2}、朝上和 150 秒时限。目标分由 50 调至 75。牛排加烤土豆正好达标，单独完成牛腩也能达标。

只替换 kLevel2Tiles 的第 4 行（下标 3），在第 10 列增加牛肉箱。

```text
旧  #..W.#.B..#
新  #..W.#.B.M#
```

替换 kLevel2OrderSchedule 的内容。第三个字段是订单持续秒数，截止时间等于出现时间加持续秒数。

```cpp
{0.0,  DishId::Steak,                90.0},
{0.0,  DishId::BakedPotato,          85.0},
{20.0, DishId::TomatoPotatoBeefStew, 130.0},
{85.0, DishId::Salad,                65.0},
```

最多同时显示 3 单。若一直不交菜，第 85 秒先移除到期的烤土豆，再发沙拉。若把沙拉提前，满单时它可能被跳过。

## 4. 合并与联调

1. B 先单独合入公共枚举。三人在工作区干净时切回 main，执行 `git pull --ff-only`，再各自开分支。
2. A 做工位，C 做显示，B 做菜谱和订单。建议先合入 A、C 的支持代码，最后由 B 启用第二关配置。
3. 三人同步合并后的 main，重新编译，按下表验收。出现问题时记录关卡、时间、操作和实际结果。

| 负责人 | 操作 | 预期结果 |
|---|---|---|
| A + C | 走到 M 旁取肉，分别测试加热满 5 秒、满 8 秒 | 看到牛肉箱和手持牛肉，两次分别得到熟肉、焦肉 |
| B + C | 第二关不交菜，观察 0、20、85 秒 | 开局两单，20 秒出现牛腩，85 秒沙拉替换烤土豆 |
| ABC | 交一份牛排，再交一份烤土豆 | 分数依次为 45、75，每次只消耗对应的一单和一个盘子 |
| ABC | 重开后等牛腩订单出现，三份熟食材换序装盘交付 | 匹配牛腩并加 80 分，牛排订单不被误消耗 |
| B | 测试焦牛肉、两份熟牛肉、熟番茄加熟牛肉 | 均不匹配菜单，交付失败不扣盘、不加分 |
| ABC | 重玩第一关 | 原有取料、切配、交菜和结算正常 |
