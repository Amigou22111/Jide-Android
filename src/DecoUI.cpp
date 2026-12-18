#include "DecoUI.hpp"
#include "PreviewLayer.hpp"
#include "DecoManager.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kCardsPerPage = 12;
constexpr ccColor3B kPalette[] = {
    {245,245,245}, {255,80,80}, {255,155,55}, {255,220,65}, {120,230,90},
    {65,210,220}, {75,135,255}, {160,95,255}, {245,100,205}, {90,235,180}
};
CCScale9Sprite* panelSprite(char const* frame, ccColor3B color, CCSize size) {
    auto* panel = CCScale9Sprite::create(frame);
    if (!panel) panel = CCScale9Sprite::create("square01_001.png");
    if (!panel) panel = CCScale9Sprite::create("GJ_button_01.png");
    if (!panel) return nullptr;
    panel->setColor(color);
    panel->setContentSize(size);
    return panel;
}
CCSprite* getDecoSprite(int decoID) {
    if (auto* toolbox = ObjectToolbox::sharedState()) {
        auto const* name = toolbox->intKeyToFrame(decoID);
        if (name && *name) {
            if (auto* sprite = CCSprite::createWithSpriteFrameName(name)) return sprite;
        }
    }
    auto* object = GameObject::createWithKey(decoID);
    if (object) {
        auto* texture = object->getTexture();
        auto* sprite = texture ? CCSprite::createWithTexture(texture) : nullptr;
        object->release();
        if (sprite) return sprite;
    }
    auto* fallback = CCSprite::createWithSpriteFrameName("square01_001.png");
    if (fallback) fallback->setColor({200,200,200});
    return fallback;
}
}

DecoUI* DecoUI::create() {
    auto* ret = new DecoUI();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

CCMenuItemSpriteExtra* DecoUI::makePill(char const* title, CCObject* target, SEL_MenuHandler callback, CCSize size) {
    auto* bg = panelSprite("GJ_button_01.png", {90,65,135}, size);
    if (!bg) return nullptr;
    auto* label = geode::Label::create(title, "goldFont.fnt");
    if (label) { label->setScale(0.52f); bg->addChild(label); label->setPosition(size / 2); }
    return CCMenuItemSpriteExtra::create(bg, target, callback);
}

bool DecoUI::init() {
    if (!CCLayer::init()) return false;
    m_styles = DecoManager::loadStyles();
    auto visible = CCDirector::sharedDirector()->getVisibleSize();
    float scale = std::min(visible.width / 1050.f, visible.height / 650.f);
    this->setPosition(visible / 2);
    this->setScale(scale);

    auto* bg = panelSprite("GJ_square01.png", {120,60,170}, {1000,600});
    if (!bg) return false;
    bg->setAnchorPoint({0.5f,0.5f});
    bg->setPosition({0,0});
    this->addChild(bg, 0);
    m_container = bg;

    auto* closeSprite = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    if (closeSprite) {
        auto* close = CCMenuItemSpriteExtra::create(closeSprite, this, menu_selector(DecoUI::onClose));
        auto* closeMenu = CCMenu::create(close, nullptr);
        closeMenu->setPosition({0,0});
        close->setPosition({-465,265});
        bg->addChild(closeMenu, 20);
    }

    auto* heading = geode::Label::create("JIDE AUTO DECO", "bigFont.fnt");
    if (heading) {
        heading->setScale(0.9f);
        heading->setColor({255,220,60});
        heading->setPosition({-215,260});
        bg->addChild(heading, 5);
    }

    auto* headerMenu = CCMenu::create();
    headerMenu->setPosition({0,0});
    bg->addChild(headerMenu, 10);
    const char* tabs[] = {"GENERATE","TOOLS","ABOUT","HELP"};
    for (int i=0;i<4;i++) {
        auto* item = makePill(tabs[i], this, i==3 ? menu_selector(DecoUI::onHelp) : menu_selector(DecoUI::onNoop), {104,40});
        if (!item) continue;
        item->setPosition({80.f + i*116.f, 260.f});
        headerMenu->addChild(item);
    }

    auto* section = geode::Label::create("CHOOSE A DECORATION STYLE", "goldFont.fnt");
    if (section) { section->setScale(0.55f); section->setColor({230,220,255}); section->setAnchorPoint({0,0.5f}); section->setPosition({-465,205}); bg->addChild(section); }

    m_cardArea = CCNode::create();
    m_cardArea->setContentSize({960,330});
    m_cardArea->setAnchorPoint({0.5f,0.5f});
    m_cardArea->setPosition({0,5});
    bg->addChild(m_cardArea, 2);
    rebuildStyleCards();

    m_bottom = CCNode::create();
    m_bottom->setContentSize({960,150});
    m_bottom->setPosition({-480,-270});
    bg->addChild(m_bottom, 3);
    updateBottomPanel();
    return true;
}

void DecoUI::onEnter() {
    CCLayer::onEnter();
    auto visible = CCDirector::sharedDirector()->getVisibleSize();
    this->setPosition(visible / 2);
}

void DecoUI::rebuildStyleCards() {
    if (!m_cardArea) return;
    m_cardArea->removeAllChildrenWithCleanup(true);
    m_styleCards.clear();
    m_cardMenu = CCMenu::create();
    m_cardMenu->setPosition({0,0});
    m_cardArea->addChild(m_cardMenu);
    int first = m_pageIndex * kCardsPerPage;
    for (int slot=0; slot<kCardsPerPage; ++slot) {
        int index = first + slot;
        if (index >= static_cast<int>(m_styles.size())) break;
        int col = slot % 4, row = slot / 4;
        CCPoint pos = {-360.f + col*245.f, 125.f - row*145.f};
        auto* cardBg = panelSprite("GJ_square02.png", {34,30,48}, {220,130});
        if (!cardBg) continue;
        auto* card = CCMenuItemSpriteExtra::create(cardBg, this, menu_selector(DecoUI::onStyleSelected));
        card->setTag(index);
        card->setPosition(pos);
        m_cardMenu->addChild(card);
        m_styleCards.push_back(card);

        auto const& style = m_styles[static_cast<size_t>(index)];
        if (!style.rules.empty()) {
            auto const& ids = style.rules.front().decoIDs;
            int shown = std::min(4, static_cast<int>(ids.size()));
            for (int j=0;j<shown;j++) {
                auto* sprite = getDecoSprite(ids[static_cast<size_t>(j)]);
                if (!sprite) continue;
                sprite->setScale(0.65f);
                sprite->setPosition({-54.f + j*36.f, 18.f + (j%2)*9.f});
                card->addChild(sprite, 2);
            }
        }
        auto* name = geode::Label::create(style.name, "goldFont.fnt");
        if (name) { name->setScale(0.48f); name->setPosition({110,17}); name->setColor({255,255,255}); card->addChild(name,5); }

        auto* frame = panelSprite("GJ_square01.png", {255,220,60}, {226,136});
        if (frame) { frame->setPosition({110,65}); frame->setOpacity(90); frame->setVisible(index==m_styleIndex); card->addChild(frame,1); }
        auto* check = CCSprite::createWithSpriteFrameName("GJ_checkBtn_001.png");
        if (check) { check->setPosition({195,105}); check->setScale(0.55f); check->setVisible(index==m_styleIndex); card->addChild(check,6); }
    }
    auto* prev = makePill("<", this, menu_selector(DecoUI::onPagePrev), {48,38});
    auto* next = makePill(">", this, menu_selector(DecoUI::onPageNext), {48,38});
    if (prev) { prev->setPosition({-455,-155}); m_cardMenu->addChild(prev); }
    if (next) { next->setPosition({455,-155}); m_cardMenu->addChild(next); }
}

void DecoUI::updateBottomPanel() {
    if (!m_bottom) return;
    m_bottom->removeAllChildrenWithCleanup(true);
    auto* styleLabel = geode::Label::create(m_styles.empty() ? "NO STYLES FOUND" : m_styles[static_cast<size_t>(std::clamp(m_styleIndex,0,static_cast<int>(m_styles.size())-1))].name, "goldFont.fnt");
    if (styleLabel) { styleLabel->setAnchorPoint({0,0.5f}); styleLabel->setScale(0.7f); styleLabel->setColor({255,220,60}); styleLabel->setPosition({0,105}); m_bottom->addChild(styleLabel); }
    std::string counter = m_styles.empty() ? "0 / 0" : std::to_string(m_styleIndex+1)+" / "+std::to_string(m_styles.size());
    auto* count = geode::Label::create(counter, "chatFont.fnt");
    if (count) { count->setScale(0.5f); count->setPosition({125,105}); m_bottom->addChild(count); }

    auto* original = geode::Label::create("ORIGINAL", "goldFont.fnt");
    if (original) { original->setScale(0.42f); original->setPosition({260,108}); m_bottom->addChild(original); }
    auto* colors = CCMenu::create(); colors->setPosition({0,0}); m_bottom->addChild(colors);
    for (int i=0;i<10;i++) {
        auto* square = CCSprite::createWithSpriteFrameName("square01_001.png");
        if (!square) square = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        if (!square) continue;
        square->setScale(0.48f);
        if (i>0) square->setColor(kPalette[i]);
        auto* item = CCMenuItemSpriteExtra::create(square, this, menu_selector(DecoUI::onColorSelected));
        item->setTag(i);
        item->setPosition({210.f+i*34.f,70.f});
        colors->addChild(item);
        if (i==m_colorIndex) {
            auto* marker = CCSprite::createWithSpriteFrameName("GJ_checkBtn_001.png");
            if (marker) { marker->setScale(0.35f); marker->setPosition({14,14}); item->addChild(marker); }
        }
    }
    auto* preview = makePill("PREVIEW", this, menu_selector(DecoUI::onPreview), {116,48});
    auto* decorate = makePill("DECORATE", this, menu_selector(DecoUI::onApply), {116,48});
    if (preview) { preview->setPosition({650,73}); preview->setColor({80,220,240}); colors->addChild(preview); }
    if (decorate) { decorate->setPosition({790,73}); decorate->setColor({120,230,60}); colors->addChild(decorate); }
    std::string intensityText = std::to_string(static_cast<int>(std::round(m_intensity*100.f))) + "%";
    auto* intensity = makePill(intensityText.c_str(), this, menu_selector(DecoUI::onIntensity), {92,44});
    if (intensity) { intensity->setPosition({910,73}); colors->addChild(intensity); m_intensityLabel = geode::Label::create("100%", "goldFont.fnt"); }
    auto* colours = geode::Label::create("COLOURS", "goldFont.fnt");
    if (colours) { colours->setScale(0.4f); colours->setPosition({250,38}); m_bottom->addChild(colours); }
    auto* structure = geode::Label::create("STRUCTURE", "goldFont.fnt");
    if (structure) { structure->setScale(0.4f); structure->setPosition({390,38}); m_bottom->addChild(structure); }
    auto* toolsIcon = CCSprite::createWithSpriteFrameName("GJ_paintBtn_001.png");
    if (!toolsIcon) toolsIcon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    if (toolsIcon) { toolsIcon->setScale(0.55f); toolsIcon->setPosition({250,16}); m_bottom->addChild(toolsIcon); }
    auto* structureIcon = CCSprite::createWithSpriteFrameName("GJ_hammerBtn_001.png");
    if (!structureIcon) structureIcon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    if (structureIcon) { structureIcon->setScale(0.55f); structureIcon->setPosition({390,16}); m_bottom->addChild(structureIcon); }
}

void DecoUI::selectStyle(int index) {
    if (index<0 || index>=static_cast<int>(m_styles.size())) return;
    m_styleIndex=index;
    for (auto* card : m_styleCards) {
        for (unsigned i=0;i<card->getChildrenCount();++i) {
            auto* child=static_cast<CCNode*>(card->getChildren()->objectAtIndex(i));
            if (child && child->getTag()==-1001) child->setVisible(card->getTag()==m_styleIndex);
        }
    }
    rebuildStyleCards();
    updateBottomPanel();
}
void DecoUI::onStyleSelected(CCObject* sender) { auto* item=typeinfo_cast<CCMenuItem*>(sender); if (item) selectStyle(item->getTag()); }
void DecoUI::onColorSelected(CCObject* sender) { auto* item=typeinfo_cast<CCMenuItem*>(sender); if (item) { m_colorIndex=item->getTag(); updateBottomPanel(); } }
void DecoUI::onPagePrev(CCObject*) { if (m_pageIndex>0) { --m_pageIndex; rebuildStyleCards(); } }
void DecoUI::onPageNext(CCObject*) { if ((m_pageIndex+1)*kCardsPerPage<static_cast<int>(m_styles.size())) { ++m_pageIndex; rebuildStyleCards(); } }
void DecoUI::onClose(CCObject*) { PreviewLayer::hide(); this->removeFromParentAndCleanup(true); }
void DecoUI::onPreview(CCObject*) {
    auto* ed=LevelEditorLayer::get();
    if (!ed) return;
    PreviewLayer::show(ed,m_styleIndex,m_colorIndex,m_intensity);
}
void DecoUI::onApply(CCObject*) {
    auto* ed=LevelEditorLayer::get();
    if (!ed) return;
    auto* ui=EditorUI::get();
    auto* selected=ui ? ui->getSelectedObjects() : nullptr;
    if (!selected || selected->count()==0) { geode::Notification::create("Select objects first")->show(); return; }
    DecoManager::applyToSelection(ed,m_styleIndex,m_colorIndex,m_intensity);
    PreviewLayer::hide();
}
void DecoUI::onCancel(CCObject*) { PreviewLayer::hide(); if (auto* help=this->getChildByTag(9009)) help->removeFromParentAndCleanup(true); }
void DecoUI::onIntensity(CCObject*) {
    if (m_intensity==1.f) m_intensity=0.75f;
    else if (m_intensity==0.75f) m_intensity=0.5f;
    else if (m_intensity==0.5f) m_intensity=0.25f;
    else m_intensity=1.f;
    updateBottomPanel();
}
void DecoUI::showHelp() {
    auto* layer=CCLayerColor::create({20,15,35,235},420,180);
    if (!layer) return;
    layer->setPosition({-210,-90});
    auto* text=geode::Label::create("Choose a style, colour and intensity.\nPREVIEW shows the result; DECORATE applies it.", "chatFont.fnt");
    if (text) { text->setScale(0.55f); text->setPosition({210,90}); layer->addChild(text); }
    auto* close=makePill("GOT IT",this,menu_selector(DecoUI::onCancel),{100,40});
    if (close) { close->setPosition({210,25}); auto* menu=CCMenu::create(close,nullptr); menu->setPosition({0,0}); layer->addChild(menu); }
    layer->setTag(9009);
    this->addChild(layer,100);
}
void DecoUI::onHelp(CCObject*) { showHelp(); }
void DecoUI::onNoop(CCObject*) {}
