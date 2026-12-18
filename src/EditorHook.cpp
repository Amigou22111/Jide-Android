#include <Geode/modify/EditorUI.hpp>
#include "DecoUI.hpp"

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelLevelEditorLayer* ed) {
        if (!EditorUI::init(ed)) return false;
        auto* sprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        if (!sprite) return true;
        auto* btn = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyEditorUI::onDeco));
        if (!btn) return true;
        btn->setID("jide-deco-btn");
        if (auto* menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onDeco(CCObject*) {
        if (auto* ed = LevelEditorLayer::get()) {
            auto* ui = DecoUI::create();
            if (ui) { ui->setPosition({50, 100}); ed->addChild(ui, 1001); }
        }
    }
};