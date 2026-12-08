#pragma once

#include <array>
#include <string>
#include <vector>

#include "../Common/KitchenTypes.h"

namespace cocos2d {
class DrawNode;
class Label;
class Node;
} // namespace cocos2d

namespace kitchen {

// C 的游戏内界面。读取快照和操作结果，在场景节点上更新画面。
// 遵循“单向数据流”：只读取 GameSnapshot / ActionResult / OrderExpired，不修改任何游戏规则状态。
class HudView {
public:
    static constexpr std::size_t kMaxOrderCards = 3;

    void attachTo(cocos2d::Node& parent);
    void render(const GameSnapshot& state);
    void showFeedback(const ActionResult& result);
    void showExpired(const OrderExpired& order);

    // 纯文本格式化辅助接口（静态无状态，便于复用与单元测试）
    static std::string dishName(DishId dish);
    static std::string foodName(FoodType type);
    static std::string foodStateName(FoodState state);
    static std::string formatRecipe(const std::vector<Ingredient>& required);
    static std::string formatFeedback(const ActionResult& result);
    static std::string formatExpired(const OrderExpired& order);
    static std::string formatTime(double seconds);

private:
    struct OrderCardSlot {
        cocos2d::Node* root = nullptr;
        cocos2d::DrawNode* background = nullptr;
        cocos2d::Label* titleLabel = nullptr;
        cocos2d::Label* recipeLabel = nullptr;
        cocos2d::Label* timerLabel = nullptr;
        float width = 0.0f;
        float height = 0.0f;
    };

    void updateOrderCards(const std::vector<OrderSnapshot>& orders);
    static void drawCardBox(cocos2d::DrawNode* node, float width, float height,
                            bool urgent);

    cocos2d::Node* root_ = nullptr;
    cocos2d::Label* levelLabel_ = nullptr;
    cocos2d::Label* scoreLabel_ = nullptr;
    cocos2d::Label* timerLabel_ = nullptr;
    cocos2d::Label* feedbackLabel_ = nullptr;
    cocos2d::Label* expiredLabel_ = nullptr;
    std::array<OrderCardSlot, kMaxOrderCards> orderCards_{};
};

} // namespace kitchen
