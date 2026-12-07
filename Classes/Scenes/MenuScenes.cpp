#include "MenuScenes.h"

// TODO(C): 实现主菜单和关卡选择。
// 主菜单提供开始、操作说明和退出。开始进入关卡选择。
// 选择页把编号 1 或 2 传给 GameScene::create；首轮未开放关卡可显示提示。
// 使用场景切换管理菜单。暂停页和结算页在同一个 GameScene 内显示，重开时才能
// 继续调用当前 GameSession。等菜单可用后，再到 AppDelegate 修改第一个场景。
