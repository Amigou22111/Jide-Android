#include <Geode/modify/MenuLayer.hpp>
#include "DecoUI.hpp"

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto* sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!sprite) return true;
        auto* btn = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyMenuLayer::onJide));
        if (!btn) return true;
        btn->setID("jide-menu-btn");
        if (auto* menu = this->getChildByID("main-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onJide(CCObject*) {
        auto* ui = DecoUI::create();
        if (ui) { ui->setPosition({100, 100}); this->addChild(ui, 1000); }
    }
};