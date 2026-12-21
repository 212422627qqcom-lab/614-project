#include "MenuScenes.h"

#include <algorithm>
#include <string>

#include "cocos2d.h"
#include "GameScene.h"

namespace kitchen {

namespace {

constexpr const char* kUiFont = "Microsoft YaHei";

cocos2d::MenuItemLabel* makeMenuButton(const std::string& text,
                                       float fontSize,
                                       const cocos2d::Color3B& color,
                                       const cocos2d::ccMenuCallback& callback) {
    auto* label = cocos2d::Label::createWithSystemFont(text, kUiFont, fontSize);
    label->setColor(color);
    return cocos2d::MenuItemLabel::create(label, callback);
}

class MainMenuScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(MainMenuScene);

    bool init() override {
        if (!cocos2d::Scene::init()) {
            return false;
        }

        const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
        const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
        const float centerX = origin.x + visibleSize.width * 0.5f;
        const float centerY = origin.y + visibleSize.height * 0.5f;
        const float scale = std::max(0.75f, visibleSize.height / 640.0f);

        auto* bg = cocos2d::LayerColor::create(cocos2d::Color4B(26, 32, 44, 255));
        addChild(bg, 0);

        auto* title = cocos2d::Label::createWithSystemFont(
            "限时餐厅 · Kitchen 614", kUiFont, 42.0f * scale);
        title->setPosition(cocos2d::Vec2(centerX, centerY + 150.0f * scale));
        title->setColor(cocos2d::Color3B(255, 224, 130));
        addChild(title, 10);

        auto* subtitle = cocos2d::Label::createWithSystemFont(
            "按订单取料、切配、加热、装盘并在限时内交付", kUiFont, 18.0f * scale);
        subtitle->setPosition(cocos2d::Vec2(centerX, centerY + 100.0f * scale));
        subtitle->setColor(cocos2d::Color3B(185, 200, 220));
        addChild(subtitle, 10);

        const float btnFont = 26.0f * scale;
        auto* startBtn = makeMenuButton(
            "开始游戏", btnFont, cocos2d::Color3B(120, 235, 145),
            [](cocos2d::Ref* /*sender*/) {
                cocos2d::Director::getInstance()->replaceScene(createLevelSelectScene());
            });
        auto* helpBtn = makeMenuButton(
            "操作说明", btnFont, cocos2d::Color3B(140, 210, 255),
            [this](cocos2d::Ref* /*sender*/) {
                if (helpLayer_ != nullptr) {
                    helpLayer_->setVisible(true);
                }
            });
        auto* exitBtn = makeMenuButton(
            "退出游戏", btnFont, cocos2d::Color3B(255, 140, 140),
            [](cocos2d::Ref* /*sender*/) {
                cocos2d::Director::getInstance()->end();
            });

        auto* menu = cocos2d::Menu::create(startBtn, helpBtn, exitBtn, nullptr);
        menu->alignItemsVerticallyWithPadding(24.0f * scale);
        menu->setPosition(cocos2d::Vec2(centerX, centerY - 40.0f * scale));
        addChild(menu, 10);

        setupHelpOverlay(centerX, centerY, scale);
        return true;
    }

private:
    void setupHelpOverlay(float centerX, float centerY, float scale) {
        helpLayer_ = cocos2d::LayerColor::create(cocos2d::Color4B(0, 0, 0, 200));
        helpLayer_->setVisible(false);
        addChild(helpLayer_, 50);

        auto* heading = cocos2d::Label::createWithSystemFont(
            "操作与菜谱说明", kUiFont, 30.0f * scale);
        heading->setPosition(cocos2d::Vec2(centerX, centerY + 195.0f * scale));
        heading->setColor(cocos2d::Color3B(255, 224, 130));
        helpLayer_->addChild(heading);

        const std::string helpText =
            "【按键操作】\n"
            "  W / A / S / D 或 方向键：按格移动并转向\n"
            "  E：取料、放上/取下工位、装盘、出餐、丢弃\n"
            "  空格（Space）：在切菜台切配食材（切 3 次完成）\n"
            "  Esc：暂停 / 继续游戏\n\n"
            "【加工与菜谱规则】\n"
            "  灶台加热：5 秒完成，8 秒烧焦（烧焦菜品无法出餐，请丢进垃圾桶）\n"
            "  番茄汤（40分）：番茄(切配 -> 加热) 装盘\n"
            "  田园沙拉（20分）：番茄(切配) + 生菜(切配) 装盘\n"
            "  烤土豆（30分）：土豆(直接加热) 装盘\n"
            "  牛排（45分）：生牛肉直接加热后装盘\n"
            "  番茄土豆牛腩（80分）：番茄切配后加热，土豆和牛肉分别直接加热，三份熟食材装入同一盘";

        auto* body = cocos2d::Label::createWithSystemFont(
            helpText, kUiFont, 15.5f * scale);
        body->setPosition(cocos2d::Vec2(centerX, centerY + 5.0f * scale));
        body->setColor(cocos2d::Color3B(230, 238, 248));
        helpLayer_->addChild(body);

        auto* closeBtn = makeMenuButton(
            "返回主菜单", 22.0f * scale, cocos2d::Color3B(140, 210, 255),
            [this](cocos2d::Ref* /*sender*/) {
                helpLayer_->setVisible(false);
            });
        auto* closeMenu = cocos2d::Menu::create(closeBtn, nullptr);
        closeMenu->setPosition(cocos2d::Vec2(centerX, centerY - 210.0f * scale));
        helpLayer_->addChild(closeMenu);
    }

    cocos2d::LayerColor* helpLayer_ = nullptr;
};

class LevelSelectScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(LevelSelectScene);

    bool init() override {
        if (!cocos2d::Scene::init()) {
            return false;
        }

        const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
        const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
        const float centerX = origin.x + visibleSize.width * 0.5f;
        const float centerY = origin.y + visibleSize.height * 0.5f;
        const float scale = std::max(0.75f, visibleSize.height / 640.0f);

        auto* bg = cocos2d::LayerColor::create(cocos2d::Color4B(26, 32, 44, 255));
        addChild(bg, 0);

        auto* title = cocos2d::Label::createWithSystemFont(
            "选择厨房关卡", kUiFont, 36.0f * scale);
        title->setPosition(cocos2d::Vec2(centerX, centerY + 155.0f * scale));
        title->setColor(cocos2d::Color3B(255, 224, 130));
        addChild(title, 10);

        const float btnFont = 24.0f * scale;
        auto* level1Btn = makeMenuButton(
            "关卡 1：标准厨房（番茄汤 / 田园沙拉）", btnFont,
            cocos2d::Color3B(130, 235, 155),
            [this](cocos2d::Ref* /*sender*/) {
                enterLevel(1);
            });
        auto* level2Btn = makeMenuButton(
            "关卡 2：分隔厨房（牛排 / 烤土豆 / 番茄土豆牛腩 / 沙拉）", 22.0f * scale,
            cocos2d::Color3B(140, 210, 255),
            [this](cocos2d::Ref* /*sender*/) {
                enterLevel(2);
            });
        auto* backBtn = makeMenuButton(
            "返回主菜单", 22.0f * scale, cocos2d::Color3B(210, 215, 225),
            [](cocos2d::Ref* /*sender*/) {
                cocos2d::Director::getInstance()->replaceScene(createMainMenuScene());
            });

        auto* menu = cocos2d::Menu::create(level1Btn, level2Btn, backBtn, nullptr);
        menu->alignItemsVerticallyWithPadding(28.0f * scale);
        menu->setPosition(cocos2d::Vec2(centerX, centerY - 10.0f * scale));
        addChild(menu, 10);

        statusLabel_ = cocos2d::Label::createWithSystemFont("", kUiFont, 18.0f * scale);
        statusLabel_->setPosition(cocos2d::Vec2(centerX, centerY - 165.0f * scale));
        statusLabel_->setColor(cocos2d::Color3B(255, 125, 125));
        addChild(statusLabel_, 10);

        return true;
    }

private:
    void enterLevel(int levelId) {
        GameScene* scene = GameScene::create(levelId);
        if (scene == nullptr) {
            // 协议约定：startLevel 失败时停留在关卡选择页并显示明确提示
            if (statusLabel_ != nullptr) {
                statusLabel_->setString("关卡 " + std::to_string(levelId) +
                                        " 暂未开放或加载失败，请选择其他关卡。");
            }
            return;
        }
        cocos2d::Director::getInstance()->replaceScene(scene);
    }

    cocos2d::Label* statusLabel_ = nullptr;
};

} // namespace

cocos2d::Scene* createMainMenuScene() {
    return MainMenuScene::create();
}

cocos2d::Scene* createLevelSelectScene() {
    return LevelSelectScene::create();
}

} // namespace kitchen
