#include "DecoUI.hpp"
#include "PreviewLayer.hpp"
#include "DecoManager.hpp"
#include <algorithm>
#include <string>

using namespace geode::prelude;

static const ccColor3B kPaletteUI[10] = {
    {255,255,255}, {255,80,80}, {80,255,80}, {80,160,255}, {255,220,80},
    {255,80,255}, {80,255,220}, {255,140,60}, {160,80,255}, {120,255,120}
};

DecoUI* DecoUI::create() {
    auto* ret = new DecoUI();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    delete ret; return nullptr;
}

bool DecoUI::init() {
    if (!CCLayer::init()) return false;
    auto vs = CCDirector::sharedDirector()->getVisibleSize();
    this->setContentSize(vs);
    this->setPosition({0,0});
    this->setTouchEnabled(false);

    m_ambienceOn = Mod::get()->getSavedValue<bool>("ambience", true);
    m_syncOn = Mod::get()->getSavedValue<bool>("sync", true);
    m_styles = DecoManager::loadStyles();
    if (m_styles.empty()) return false;

    m_container = CCNode::create();
    m_container->setContentSize({1000, 600});
    m_container->setAnchorPoint({0.5f, 0.5f});
    m_container->setPosition({vs.width/2, vs.height/2});
    float sc = std::min(vs.width/1050.f, vs.height/650.f);
    m_container->setScale(sc);
    this->addChild(m_container);

    auto* bg = CCScale9Sprite::create("GJ_square01.png");
    if (!bg) bg = CCScale9Sprite::create("square01_001.png");
    if (!bg) bg = CCScale9Sprite::create("GJ_button_01.png");
    if (!bg) return false;
    bg->setContentSize({1000, 600});
    bg->setAnchorPoint({0.5f, 0.5f});
    bg->setPosition({500, 300});
    bg->setColor({120, 60, 170});
    m_container->addChild(bg, 0);

    auto* closeMenu = CCMenu::create();
    closeMenu->setPosition({0,0});
    auto* closeSprite = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    auto* closeBtn = closeSprite ? CCMenuItemSpriteExtra::create(
        closeSprite, this, menu_selector(DecoUI::onClose)) : nullptr;
    if (closeBtn) {
        closeBtn->setScale(0.6f);
        closeBtn->setPosition({30, 570});
        closeMenu->addChild(closeBtn);
    }
    m_container->addChild(closeMenu, 10);

    auto* title = geode::Label::create("JIDE AUTO DECO", "bigFont.fnt");
    if (title) {
        title->setScale(0.7f);
        title->setColor({255, 220, 60});
        title->setPosition({260, 550});
        m_container->addChild(title, 5);
    }

    auto* topMenu = CCMenu::create();
    topMenu->setPosition({0,0});
    const char* labels[4] = {"GENERATE", "TOOLS", "ABOUT", "HELP"};
    float x = 460;
    for (int i = 0; i < 4; ++i) {
        auto* spr = CCScale9Sprite::create("GJ_button_01.png");
        if (!spr) spr = CCScale9Sprite::create("square01_001.png");
        if (!spr) continue;
        spr->setContentSize({130, 45});
        auto* item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoUI::onTopButton));
        if (!item) continue;
        item->setPosition({x, 545});
        item->setTag(i);
        topMenu->addChild(item);
        auto* lbl = geode::Label::create(labels[i], "goldFont.fnt");
        if (lbl) {
            lbl->setScale(0.45f);
            lbl->setPosition({65, 22.5f});
            spr->addChild(lbl);
        }
        x += 140;
    }
    m_container->addChild(topMenu, 5);

    m_gridMenu = CCMenu::create();
    m_gridMenu->setPosition({0,0});
    m_container->addChild(m_gridMenu, 5);
    buildGrid();

    m_paletteMenu = CCMenu::create();
    m_paletteMenu->setPosition({0,0});
    m_container->addChild(m_paletteMenu, 5);
    buildBottom();

    return true;
}

void DecoUI::buildGrid() {
    if (!m_gridMenu) return;
    m_gridMenu->removeAllChildren();
    int total = std::min((int)m_styles.size(), 8);
    for (int i = 0; i < total; ++i) {
        int col = i % 4;
        int row = i / 4;
        float cx = 40 + 107.5f + col * 230.f;
        float cy = 480 - 70.f - row * 155.f;

        auto* bg = CCScale9Sprite::create("square01_001.png");
        if (!bg) bg = CCScale9Sprite::create("GJ_button_01.png");
        if (!bg) continue;
        bg->setContentSize({215, 140});
        bg->setColor({40, 30, 60});
        auto* item = CCMenuItemSpriteExtra::create(bg, this, menu_selector(DecoUI::onStyleCard));
        if (!item) continue;
        item->setPosition({cx, cy});
        item->setTag(i);
        m_gridMenu->addChild(item);

        auto* mini = CCNode::create();
        mini->setPosition({107.5f, 85});
        if (!m_styles[i].rules.empty()) {
            auto& rule = m_styles[i].rules[0];
            for (int k = 0; k < 3 && k < (int)rule.decoIDs.size(); ++k) {
                auto* spr = DecoManager::getDecoSprite(rule.decoIDs[k]);
                if (!spr) continue;
                spr->setScale(0.5f);
                spr->setPosition({-30.f + k * 30.f, 0});
                mini->addChild(spr);
            }
        }
        item->addChild(mini);

        auto* lbl = geode::Label::create(m_styles[i].name.c_str(), "goldFont.fnt");
        if (lbl) {
            lbl->setScale(0.5f);
            lbl->setPosition({107.5f, 20});
            item->addChild(lbl);
        }

        if (i == m_styleIndex) {
            auto* frame = CCScale9Sprite::create("square01_001.png");
            if (frame) {
                frame->setContentSize({219, 144});
                frame->setColor({255, 220, 60});
                frame->setOpacity(180);
                frame->setPosition({cx, cy});
                m_gridMenu->addChild(frame, 5);
            }
            auto* check = CCSprite::createWithSpriteFrameName("GJ_checkBtn_001.png");
            if (check) {
                check->setPosition({cx + 90, cy + 50});
                check->setScale(0.5f);
                m_gridMenu->addChild(check, 6);
            }
        }
    }
}

void DecoUI::buildBottom() {
    m_nameLabel = geode::Label::create(m_styles[m_styleIndex].name.c_str(), "bigFont.fnt");
    if (m_nameLabel) {
        m_nameLabel->setScale(0.6f);
        m_nameLabel->setColor({255, 220, 60});
        m_nameLabel->setPosition({120, 75});
        m_container->addChild(m_nameLabel, 5);
    }

    m_countLabel = geode::Label::create("1 / 8", "goldFont.fnt");
    if (m_countLabel) {
        m_countLabel->setScale(0.5f);
        m_countLabel->setPosition({280, 75});
        m_container->addChild(m_countLabel, 5);
    }

    for (int i = 0; i < 10; ++i) {
        auto* sq = CCScale9Sprite::create("square01_001.png");
        if (!sq) sq = CCScale9Sprite::create("GJ_button_01.png");
        if (!sq) continue;
        sq->setContentSize({26, 26});
        sq->setColor(kPaletteUI[i]);
        auto* item = CCMenuItemSpriteExtra::create(sq, this, menu_selector(DecoUI::onColor));
        if (!item) continue;
        item->setPosition({430.f + i * 30.f, 75});
        item->setTag(i);
        m_paletteMenu->addChild(item);
    }

    auto* bottomMenu = CCMenu::create();
    bottomMenu->setPosition({0,0});
    m_container->addChild(bottomMenu, 5);

    auto* previewSpr = CCScale9Sprite::create("GJ_button_01.png");
    if (!previewSpr) previewSpr = CCScale9Sprite::create("square01_001.png");
    if (previewSpr) {
        previewSpr->setContentSize({200, 55});
        previewSpr->setColor({80, 220, 240});
        auto* previewBtn = CCMenuItemSpriteExtra::create(previewSpr, this, menu_selector(DecoUI::onPreview));
        if (previewBtn) {
            previewBtn->setPosition({330, 35});
            bottomMenu->addChild(previewBtn);
            auto* previewLbl = geode::Label::create("PREVIEW", "goldFont.fnt");
            if (previewLbl) {
                previewLbl->setScale(0.6f);
                previewLbl->setPosition({100, 27.5f});
                previewSpr->addChild(previewLbl);
            }
        }
    }

    auto* decoSpr = CCScale9Sprite::create("GJ_button_01.png");
    if (!decoSpr) decoSpr = CCScale9Sprite::create("square01_001.png");
    if (decoSpr) {
        decoSpr->setContentSize({220, 55});
        decoSpr->setColor({120, 230, 60});
        auto* decoBtn = CCMenuItemSpriteExtra::create(decoSpr, this, menu_selector(DecoUI::onDecorate));
        if (decoBtn) {
            decoBtn->setPosition({580, 35});
            bottomMenu->addChild(decoBtn);
            auto* decoLbl = geode::Label::create("DECORATE", "goldFont.fnt");
            if (decoLbl) {
                decoLbl->setScale(0.6f);
                decoLbl->setPosition({110, 27.5f});
                decoSpr->addChild(decoLbl);
            }
        }
    }

    auto* intSpr = CCScale9Sprite::create("GJ_button_01.png");
    if (!intSpr) intSpr = CCScale9Sprite::create("square01_001.png");
    if (intSpr) {
        intSpr->setContentSize({120, 45});
        intSpr->setColor({200, 200, 200});
        auto* intBtn = CCMenuItemSpriteExtra::create(intSpr, this, menu_selector(DecoUI::onIntensity));
        if (intBtn) {
            intBtn->setPosition({820, 35});
            bottomMenu->addChild(intBtn);
            m_intensityLabel = geode::Label::create("100%", "goldFont.fnt");
            if (m_intensityLabel) {
                m_intensityLabel->setScale(0.5f);
                m_intensityLabel->setPosition({60, 22.5f});
                intSpr->addChild(m_intensityLabel);
            }
        }
    }

    auto addToggle = [&](const char* text, int tag, SEL_MenuHandler selector) {
        auto* spr = CCScale9Sprite::create("GJ_button_01.png");
        if (!spr) spr = CCScale9Sprite::create("square01_001.png");
        if (!spr) return;
        spr->setContentSize({60,40});
        auto* item = CCMenuItemSpriteExtra::create(spr,this,selector);
        if (!item) return;
        item->setTag(tag); item->setPosition({tag==1?840.f:920.f,90.f}); bottomMenu->addChild(item);
        auto* label = geode::Label::create(text,"goldFont.fnt");
        if(label){label->setScale(.4f);label->setPosition({30,20});spr->addChild(label);}
    };
    addToggle("AMB",1,menu_selector(DecoUI::onAmbience));
    addToggle("SYNC",2,menu_selector(DecoUI::onSync));
    refreshEffectButtons();
    updateBottom();
}

void DecoUI::refreshEffectButtons() {
    if(!m_container) return;
    auto* menus=m_container->getChildren();
    if(!menus) return;
    for(unsigned i=0;i<menus->count();++i){
        auto* menu=typeinfo_cast<CCMenu*>(menus->objectAtIndex(i)); if(!menu) continue;
        auto* items=menu->getChildren(); if(!items) continue;
        for(unsigned j=0;j<items->count();++j){
            auto* item=typeinfo_cast<CCMenuItemSpriteExtra*>(items->objectAtIndex(j)); if(!item) continue;
            if(item->getTag()==1 || item->getTag()==2){
                auto* image=typeinfo_cast<CCNode*>(item->getChildren()->objectAtIndex(0));
                if(image) image->setColor(item->getTag()==1?(m_ambienceOn?ccColor3B{100,220,100}:ccColor3B{120,120,120}):(m_syncOn?ccColor3B{100,220,100}:ccColor3B{120,120,120}));
            }
        }
    }
}

void DecoUI::updateBottom() {
    if (m_nameLabel) m_nameLabel->setString(m_styles[m_styleIndex].name.c_str());
    if (m_countLabel) {
        std::string s = std::to_string(m_styleIndex + 1) + " / " + std::to_string(m_styles.size());
        m_countLabel->setString(s.c_str());
    }
    if (m_intensityLabel) {
        int p = (int)(m_intensity * 100.f + 0.5f);
        std::string intensityText = std::to_string(p) + "%";
        m_intensityLabel->setString(intensityText.c_str());
    }
}

void DecoUI::onClose(CCObject*) {
    PreviewLayer::hide();
    this->removeFromParentAndCleanup(true);
}

void DecoUI::onTopButton(CCObject* sender) {
    auto* node = typeinfo_cast<CCNode*>(sender);
    if (!node || node->getTag() != 3) return;
    if (auto* existing = m_container->getChildByTag(9009)) {
        existing->removeFromParentAndCleanup(true);
        return;
    }
    auto* help = CCLayerColor::create({20, 15, 35, 235}, 520, 190);
    if (!help) return;
    help->setTag(9009);
    help->setPosition({240, 205});
    auto* text = geode::Label::create("Choose a style and colour.\nPREVIEW shows the result; DECORATE applies it.", "chatFont.fnt");
    if (text) {
        text->setScale(0.65f);
        text->setPosition({260, 105});
        help->addChild(text);
    }
    m_container->addChild(help, 20);
}

void DecoUI::onStyleCard(CCObject* sender) {
    if (!sender) return;
    int tag = static_cast<CCNode*>(sender)->getTag();
    if (tag < 0 || tag >= (int)m_styles.size()) return;
    m_styleIndex = tag;
    buildGrid();
    updateBottom();
}

void DecoUI::onColor(CCObject* sender) {
    if (!sender) return;
    m_colorIndex = static_cast<CCNode*>(sender)->getTag();
}

void DecoUI::onPreview(CCObject*) {
    auto* ed = LevelEditorLayer::get();
    if (!ed) return;
    PreviewLayer::show(ed, m_styleIndex, m_colorIndex, m_intensity);
}

void DecoUI::onDecorate(CCObject*) {
    auto* ed = LevelEditorLayer::get();
    if (!ed) return;
    DecoManager::applyToSelection(ed, m_styleIndex, m_colorIndex, m_intensity);
}

void DecoUI::onAmbience(CCObject*) { m_ambienceOn=!m_ambienceOn; Mod::get()->setSavedValue<bool>("ambience",m_ambienceOn); refreshEffectButtons(); }
void DecoUI::onSync(CCObject*) { m_syncOn=!m_syncOn; Mod::get()->setSavedValue<bool>("sync",m_syncOn); refreshEffectButtons(); }

void DecoUI::onIntensity(CCObject*) {
    if (m_intensity == 1.0f) m_intensity = 0.75f;
    else if (m_intensity == 0.75f) m_intensity = 0.5f;
    else if (m_intensity == 0.5f) m_intensity = 0.25f;
    else m_intensity = 1.0f;
    updateBottom();
}
