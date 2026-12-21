#include "HudView.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "cocos2d.h"

namespace kitchen {

namespace {

constexpr const char* kUiFont = "Microsoft YaHei";
constexpr double kOrderUrgentSec = 10.0;
constexpr double kLevelUrgentSec = 15.0;

cocos2d::Color3B feedbackColorFor(ActionCode code) {
    switch (code) {
        case ActionCode::Delivered:
            return cocos2d::Color3B(110, 235, 130);
        case ActionCode::CutReady:
        case ActionCode::CutProgress:
            return cocos2d::Color3B(130, 215, 255);
        case ActionCode::BurntDish:
        case ActionCode::WrongRecipe:
        case ActionCode::NoActiveOrder:
            return cocos2d::Color3B(255, 110, 110);
        default:
            return cocos2d::Color3B(255, 215, 110);
    }
}

void triggerToastFade(cocos2d::Label* label, float holdSeconds) {
    if (label == nullptr) {
        return;
    }
    label->stopAllActions();
    label->setVisible(true);
    label->setOpacity(255);
    label->runAction(cocos2d::Sequence::create(
        cocos2d::DelayTime::create(holdSeconds),
        cocos2d::FadeOut::create(0.4f),
        nullptr));
}

} // namespace

void HudView::attachTo(cocos2d::Node& parent) {
    if (root_ != nullptr) {
        root_->removeFromParent();
        root_ = nullptr;
    }

    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();

    root_ = cocos2d::Node::create();
    parent.addChild(root_, 100);

    // 顶部状态栏高度按屏幕高度自适应，兼容 480x320 与 960x640 等分辨率
    const float barHeight = std::max(58.0f, visibleSize.height * 0.17f);
    const float topY = origin.y + visibleSize.height;
    const float barBottomY = topY - barHeight;
    const float scale = std::max(0.7f, visibleSize.height / 640.0f);

    auto* topBg = cocos2d::DrawNode::create();
    topBg->drawSolidRect(
        cocos2d::Vec2(origin.x, barBottomY),
        cocos2d::Vec2(origin.x + visibleSize.width, topY),
        cocos2d::Color4F(0.11f, 0.13f, 0.17f, 0.92f));
    topBg->drawLine(
        cocos2d::Vec2(origin.x, barBottomY),
        cocos2d::Vec2(origin.x + visibleSize.width, barBottomY),
        cocos2d::Color4F(0.35f, 0.42f, 0.52f, 1.0f));
    root_->addChild(topBg);

    // 左侧：关卡编号、总分/目标分、总倒计时
    const float leftX = origin.x + 16.0f * scale;
    const float infoFontSize = std::max(12.0f, 18.0f * scale);

    levelLabel_ = cocos2d::Label::createWithSystemFont("关卡 1", kUiFont, infoFontSize);
    levelLabel_->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
    levelLabel_->setPosition(cocos2d::Vec2(leftX, topY - barHeight * 0.24f));
    levelLabel_->setColor(cocos2d::Color3B(220, 230, 245));
    root_->addChild(levelLabel_);

    scoreLabel_ = cocos2d::Label::createWithSystemFont("分数: 0 / 0", kUiFont, infoFontSize);
    scoreLabel_->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
    scoreLabel_->setPosition(cocos2d::Vec2(leftX, topY - barHeight * 0.54f));
    scoreLabel_->setColor(cocos2d::Color3B(255, 224, 130));
    root_->addChild(scoreLabel_);

    timerLabel_ = cocos2d::Label::createWithSystemFont("时间: 00:00", kUiFont, infoFontSize);
    timerLabel_->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
    timerLabel_->setPosition(cocos2d::Vec2(leftX, topY - barHeight * 0.82f));
    timerLabel_->setColor(cocos2d::Color3B(180, 240, 200));
    root_->addChild(timerLabel_);

    // 右侧：预创建 3 张可复用的订单卡节点（每帧只改文字和可见性，不重复创建）
    const float cardsLeft = origin.x + visibleSize.width * 0.26f;
    const float cardsAreaWidth = visibleSize.width * 0.72f;
    const float cardGap = 10.0f * scale;
    const float cardWidth =
        (cardsAreaWidth - cardGap * static_cast<float>(kMaxOrderCards - 1)) /
        static_cast<float>(kMaxOrderCards);
    const float cardHeight = barHeight - 14.0f * scale;
    const float cardBottomY = barBottomY + 7.0f * scale;

    const float titleFont = std::max(10.5f, 14.0f * scale);
    const float detailFont = std::max(10.0f, 12.5f * scale);
    const float recipeFont = std::max(9.5f, 12.0f * scale);

    for (std::size_t i = 0; i < kMaxOrderCards; ++i) {
        OrderCardSlot& slot = orderCards_[i];
        slot.width = cardWidth;
        slot.height = cardHeight;

        slot.root = cocos2d::Node::create();
        slot.root->setPosition(cocos2d::Vec2(
            cardsLeft + static_cast<float>(i) * (cardWidth + cardGap),
            cardBottomY));
        slot.root->setVisible(false);
        root_->addChild(slot.root);

        slot.background = cocos2d::DrawNode::create();
        drawCardBox(slot.background, cardWidth, cardHeight, false);
        slot.root->addChild(slot.background);

        slot.titleLabel = cocos2d::Label::createWithSystemFont("", kUiFont, titleFont);
        slot.titleLabel->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
        slot.titleLabel->setPosition(cocos2d::Vec2(7.0f * scale, cardHeight * 0.79f));
        slot.titleLabel->setColor(cocos2d::Color3B::WHITE);
        slot.root->addChild(slot.titleLabel);

        slot.timerLabel = cocos2d::Label::createWithSystemFont("", kUiFont, detailFont);
        slot.timerLabel->setAnchorPoint(cocos2d::Vec2(1.0f, 0.5f));
        slot.timerLabel->setPosition(cocos2d::Vec2(cardWidth - 7.0f * scale, cardHeight * 0.79f));
        slot.timerLabel->setColor(cocos2d::Color3B(175, 240, 195));
        slot.root->addChild(slot.timerLabel);

        slot.recipeLabel = cocos2d::Label::createWithSystemFont("", kUiFont, recipeFont);
        slot.recipeLabel->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
        slot.recipeLabel->setPosition(cocos2d::Vec2(7.0f * scale, cardHeight * 0.34f));
        slot.recipeLabel->setColor(cocos2d::Color3B(215, 225, 235));
        slot.recipeLabel->setDimensions(cardWidth - 14.0f * scale, cardHeight * 0.54f);
        slot.recipeLabel->setVerticalAlignment(cocos2d::TextVAlignment::CENTER);
        slot.root->addChild(slot.recipeLabel);
    }

    // 底部：操作提示与订单超时提示（分开两行，避免互相覆盖）
    const float centerX = origin.x + visibleSize.width * 0.5f;
    const float feedbackFont = std::max(12.0f, 18.0f * scale);

    feedbackLabel_ = cocos2d::Label::createWithSystemFont("", kUiFont, feedbackFont);
    feedbackLabel_->setPosition(cocos2d::Vec2(centerX, origin.y + 24.0f * scale));
    feedbackLabel_->setVisible(false);
    root_->addChild(feedbackLabel_);

    expiredLabel_ = cocos2d::Label::createWithSystemFont("", kUiFont, feedbackFont * 0.9f);
    expiredLabel_->setPosition(cocos2d::Vec2(centerX, origin.y + 50.0f * scale));
    expiredLabel_->setColor(cocos2d::Color3B(255, 115, 115));
    expiredLabel_->setVisible(false);
    root_->addChild(expiredLabel_);
}

void HudView::render(const GameSnapshot& state) {
    if (root_ == nullptr) {
        return;
    }

    std::string levelText = "关卡 " + std::to_string(state.levelId);
    if (state.phase == GamePhase::Paused) {
        levelText += " [已暂停]";
    } else if (state.phase == GamePhase::Finished) {
        levelText += " [已结束]";
    }
    levelLabel_->setString(levelText);

    scoreLabel_->setString("分数: " + std::to_string(state.score) +
                           " / " + std::to_string(state.targetScore));

    timerLabel_->setString("时间: " + formatTime(state.remainingSec));
    if (state.remainingSec <= kLevelUrgentSec && state.phase == GamePhase::Playing) {
        timerLabel_->setColor(cocos2d::Color3B(255, 105, 105));
    } else {
        timerLabel_->setColor(cocos2d::Color3B(180, 240, 200));
    }

    updateOrderCards(state.orders);
}

void HudView::showFeedback(const ActionResult& result) {
    if (feedbackLabel_ == nullptr) {
        return;
    }
    const std::string message = formatFeedback(result);
    if (message.empty()) {
        return;
    }
    feedbackLabel_->setString(message);
    feedbackLabel_->setColor(feedbackColorFor(result.code));
    triggerToastFade(feedbackLabel_, 2.2f);
}

void HudView::showExpired(const OrderExpired& order) {
    if (expiredLabel_ == nullptr) {
        return;
    }
    expiredLabel_->setString(formatExpired(order));
    triggerToastFade(expiredLabel_, 2.8f);
}

void HudView::updateOrderCards(const std::vector<OrderSnapshot>& orders) {
    for (std::size_t i = 0; i < kMaxOrderCards; ++i) {
        OrderCardSlot& slot = orderCards_[i];
        if (slot.root == nullptr) {
            continue;
        }
        if (i >= orders.size()) {
            slot.root->setVisible(false);
            continue;
        }

        const OrderSnapshot& order = orders[i];
        slot.root->setVisible(true);

        const bool urgent = order.remainingSec <= kOrderUrgentSec;
        drawCardBox(slot.background, slot.width, slot.height, urgent);

        slot.titleLabel->setString("#" + std::to_string(order.id) + " " +
                                   dishName(order.dish));
        slot.recipeLabel->setString(formatRecipe(order.required));

        char timeBuf[32] = {};
        const double clamped = std::max(0.0, order.remainingSec);
        std::snprintf(timeBuf, sizeof(timeBuf), "%.1fs", clamped);
        slot.timerLabel->setString(timeBuf);
        slot.timerLabel->setColor(urgent ? cocos2d::Color3B(255, 120, 120)
                                         : cocos2d::Color3B(175, 240, 195));
    }
}

void HudView::drawCardBox(cocos2d::DrawNode* node, float width, float height,
                          bool urgent) {
    if (node == nullptr) {
        return;
    }
    node->clear();
    const cocos2d::Color4F fill =
        urgent ? cocos2d::Color4F(0.36f, 0.14f, 0.14f, 0.95f)
               : cocos2d::Color4F(0.18f, 0.22f, 0.29f, 0.95f);
    const cocos2d::Color4F border =
        urgent ? cocos2d::Color4F(0.95f, 0.35f, 0.35f, 1.0f)
               : cocos2d::Color4F(0.45f, 0.58f, 0.72f, 1.0f);

    node->drawSolidRect(cocos2d::Vec2::ZERO, cocos2d::Vec2(width, height), fill);
    node->drawRect(cocos2d::Vec2::ZERO, cocos2d::Vec2(width, height), border);
}

std::string HudView::dishName(DishId dish) {
    switch (dish) {
        case DishId::TomatoSoup:
            return "番茄汤";
        case DishId::Salad:
            return "田园沙拉";
        case DishId::BakedPotato:
            return "烤土豆";
        case DishId::Steak:
            return "牛排";
        case DishId::TomatoPotatoBeefStew:
            return "番茄土豆牛腩";
        default:
            return "未知菜品";
    }
}

std::string HudView::foodName(FoodType type) {
    switch (type) {
        case FoodType::Tomato:
            return "番茄";
        case FoodType::Lettuce:
            return "生菜";
        case FoodType::Potato:
            return "土豆";
        case FoodType::Beef:
            return "牛肉";
        default:
            return "食材";
    }
}

std::string HudView::foodStateName(FoodState state) {
    switch (state) {
        case FoodState::Raw:
            return "生";
        case FoodState::Chopped:
            return "已切";
        case FoodState::Cooked:
            return "已熟";
        case FoodState::Burnt:
            return "烧焦";
        default:
            return "";
    }
}

std::string HudView::formatRecipe(const std::vector<Ingredient>& required) {
    std::string text;
    for (std::size_t i = 0; i < required.size(); ++i) {
        if (i > 0) {
            text += " + ";
        }
        text += foodName(required[i].type) + "(" +
                foodStateName(required[i].state) + ")";
    }
    return text;
}

std::string HudView::formatFeedback(const ActionResult& result) {
    switch (result.code) {
        case ActionCode::Ok:
            return "";
        case ActionCode::Blocked:
            return "前方被挡住了";
        case ActionCode::NoStation:
            return "面前没有可交互的工位";
        case ActionCode::HandsFull:
            return "手上已有物品";
        case ActionCode::EmptyHands:
            return "手上没有物品";
        case ActionCode::StationOccupied:
            return "工位已被占用";
        case ActionCode::StationEmpty:
            return "工位上没有物品";
        case ActionCode::InvalidItem:
            return "该物品不能在这里使用";
        case ActionCode::CutProgress:
            return "切配中...";
        case ActionCode::CutReady:
            return "切配完成！";
        case ActionCode::HeatingInProgress:
            return "还在加热中";
        case ActionCode::NeedPlate:
            return "请先装盘再出餐";
        case ActionCode::BurntDish:
            return "菜品已烧焦，无法交付";
        case ActionCode::WrongRecipe:
            return "菜谱不匹配，无法交付";
        case ActionCode::NoActiveOrder:
            return "没有这道菜的有效订单";
        case ActionCode::Delivered:
            return "交付成功 +" + std::to_string(result.scoreDelta);
        case ActionCode::NotPlaying:
            return "当前不在游戏中";
        case ActionCode::InvalidPhase:
            return "当前状态无法执行该操作";
        default:
            return "";
    }
}

std::string HudView::formatExpired(const OrderExpired& order) {
    return "订单 #" + std::to_string(order.id) + "（" +
           dishName(order.dish) + "）已超时！";
}

std::string HudView::formatTime(double seconds) {
    const int totalSec = std::max(0, static_cast<int>(std::ceil(seconds)));
    const int minutes = totalSec / 60;
    const int secs = totalSec % 60;
    char buf[16] = {};
    std::snprintf(buf, sizeof(buf), "%02d:%02d", minutes, secs);
    return buf;
}

} // namespace kitchen
