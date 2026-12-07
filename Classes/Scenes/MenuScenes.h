#pragma once

namespace cocos2d {
class Scene;
}

namespace kitchen {

// C 提供的菜单场景入口。关卡编号通过 GameScene::create 传入厨房场景。
cocos2d::Scene* createMainMenuScene();
cocos2d::Scene* createLevelSelectScene();

} // namespace kitchen
