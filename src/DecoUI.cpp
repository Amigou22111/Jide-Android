#include "DecoUI.hpp"
#include "PreviewLayer.hpp"
#include "DecoManager.hpp"

DecoUI* DecoUI::create() {
    auto* ret = new DecoUI();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

bool DecoUI::init() {
    if (!CCLayer::init()) return false;
    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    m_bg = CCLayerColor::create(ccc4(20, 20, 25, 210), 260, 180);
    if (!m_bg) return false;
    m_bg->setAnchorPoint({0, 0});
    this->addChild(m_bg);

    auto* title = geode::Label::create("Jide Deco", "bigFont.fnt");
    if (title) {
        title->setScale(0.6f);
        title->setPosition({130, 160});
        m_bg->addChild(title);
    }

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0, 0});
    m_bg->addChild(menu);

    auto addButton = [this, menu](char const* frame, SEL_MenuHandler callback, CCPoint pos) {
        auto* sprite = CCSprite::createWithSpriteFrameName(frame);
        if (!sprite) return;
        auto* button = CCMenuItemSpriteExtra::create(sprite, this, callback);
        if (!button) return;
        button->setPosition(pos);
        menu->addChild(button);
    };
    addButton("GJ_closeBtn_001.png", menu_selector(DecoUI::onClose), {240, 160});
    addButton("GJ_optionsBtn_001.png", menu_selector(DecoUI::onToggleFixed), {40, 110});
    addButton("GJ_playBtn_001.png", menu_selector(DecoUI::onPreview), {100, 110});
    addButton("GJ_okBtn_001.png", menu_selector(DecoUI::onApply), {160, 110});
    addButton("GJ_deleteBtn_001.png", menu_selector(DecoUI::onCancel), {220, 110});
    addButton("GJ_arrow_01_001.png", menu_selector(DecoUI::onStyle), {130, 65});
    return true;
}

void DecoUI::registerWithTouchDispatcher() {
    CCLayer::registerWithTouchDispatcher();
}

bool DecoUI::ccTouchBegan(CCTouch* touch, CCEvent*) {
    if (!m_bg || !touch) return false;
    auto world = touch->getLocation();
    auto local = m_bg->convertToNodeSpace(world);
    if (CCRect(0, 0, m_bg->getContentSize().width, m_bg->getContentSize().height).containsPoint(local)) {
        m_dragging = true;
        m_dragOffset = world - this->getPosition();
        return true;
    }
    return false;
}
void DecoUI::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (m_dragging && touch) this->setPosition(touch->getLocation() - m_dragOffset);
}
void DecoUI::ccTouchEnded(CCTouch*, CCEvent*) { m_dragging = false; }
void DecoUI::onClose(CCObject*) { PreviewLayer::hide(); this->removeFromParentAndCleanup(true); }
void DecoUI::onToggleFixed(CCObject*) {
    auto* mod = Mod::get();
    bool cur = mod->getSavedValue<bool>("fixed-mode");
    mod->setSavedValue("fixed-mode", !cur);
}
void DecoUI::onPreview(CCObject*) {
    auto* ed = LevelEditorLayer::get();
    if (!ed) return;
    m_previewOn = !m_previewOn;
    if (m_previewOn) PreviewLayer::show(ed, m_styleIndex);
    else PreviewLayer::hide();
}
void DecoUI::onApply(CCObject*) {
    auto* ed = LevelEditorLayer::get();
    if (!ed) return;
    DecoManager::applyToSelection(ed, m_styleIndex);
    PreviewLayer::hide();
    m_previewOn = false;
}
void DecoUI::onCancel(CCObject*) { PreviewLayer::hide(); m_previewOn = false; }
void DecoUI::onStyle(CCObject*) {
    auto styles = DecoManager::loadStyles();
    if (styles.empty()) return;
    m_styleIndex = (m_styleIndex + 1) % static_cast<int>(styles.size());
    if (m_previewOn) {
        PreviewLayer::hide();
        if (auto* ed = LevelEditorLayer::get()) PreviewLayer::show(ed, m_styleIndex);
    }
}