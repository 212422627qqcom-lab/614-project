#pragma once

#include <memory>
#include <vector>

#include "2d/CCScene.h"
#include "../Common/KitchenTypes.h"
#include "../Input/InputController.h"
#include "../UI/HudView.h"

namespace cocos2d {
class DrawNode;
class Label;
class LayerColor;
class Node;
} // namespace cocos2d

namespace kitchen {

// 会话适配器抽象基类（依赖倒置）：
// 允许 GameScene 通过同一套多态接口接入 B 的真实 GameSession 或 C 的独立预览 Mock，
// 联调切换时无需修改场景渲染与交互代码。
class ISessionBridge {
public:
    virtual ~ISessionBridge() = default;
    virtual bool startLevel(int levelId) = 0;
    virtual ActionResult dispatch(GameCommand command) = 0;
    virtual std::vector<OrderExpired> update(float dtSec) = 0;
    virtual GameSnapshot snapshot() const = 0;
};

// C 的厨房画面。接收键盘事件，通过会话接口读写整局状态。
class GameScene : public cocos2d::Scene {
public:
    static GameScene* create(int levelId);
    void update(float dt) override;
    void onExit() override;

private:
    bool initWithLevel(int levelId);
    void setupKeyboardInput();
    void setupOverlays();
    void rebuildStaticMap(const KitchenLayout& layout);
    void dispatchInput(GameCommand command);
    void render(const GameSnapshot& state);
    void showFeedback(const ActionResult& result);

    cocos2d::Vec2 gridToScreenBottomLeft(GridPos pos) const;
    void drawItemVisual(cocos2d::DrawNode* canvas, const ItemSnapshot& item,
                        const cocos2d::Vec2& center, float radius) const;
    static std::string describeItem(const ItemSnapshot& item);

    std::unique_ptr<ISessionBridge> session_;
    InputController input_;
    HudView hud_;

    // 地图几何参数（由 layout 动态计算）
    int mapRows_ = 0;
    int mapCols_ = 0;
    float tileSize_ = 48.0f;
    float mapOriginX_ = 0.0f;
    float mapOriginY_ = 0.0f;
    int renderedLevelId_ = -1;

    // 场景渲染节点（在初始化时创建，帧更新中复用）
    cocos2d::DrawNode* staticMapNode_ = nullptr;
    cocos2d::Node* stationLabelsNode_ = nullptr;
    cocos2d::DrawNode* dynamicNode_ = nullptr;
    cocos2d::Node* dynamicLabelsNode_ = nullptr;
    cocos2d::Label* heldItemLabel_ = nullptr;
    cocos2d::Label* controlHintLabel_ = nullptr;

    // 暂停与结算浮层（同一场景内显示，保留当前 GameSession）
    cocos2d::LayerColor* pauseLayer_ = nullptr;
    cocos2d::LayerColor* resultLayer_ = nullptr;
    cocos2d::Label* resultTitleLabel_ = nullptr;
    cocos2d::Label* resultScoreLabel_ = nullptr;
};

} // namespace kitchen
