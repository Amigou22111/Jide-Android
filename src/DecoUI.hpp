#pragma once
#include <Geode/Geode.hpp>
#include "DecoStyle.hpp"
#include <vector>
using namespace geode::prelude;

class DecoUI : public CCLayer {
public:
    static DecoUI* create();
    bool init() override;
    void onEnter() override;
    void onClose(CCObject*);
    void onPreview(CCObject*);
    void onApply(CCObject*);
    void onCancel(CCObject*);
    void onHelp(CCObject*);
    void onNoop(CCObject*);
    void onIntensity(CCObject*);
    void onPagePrev(CCObject*);
    void onPageNext(CCObject*);
    void onStyleSelected(CCObject*);
    void onColorSelected(CCObject*);
private:
    void rebuildStyleCards();
    void updateBottomPanel();
    void selectStyle(int index);
    void showHelp();
    CCMenuItemSpriteExtra* makePill(char const* title, CCObject* target, SEL_MenuHandler callback, CCSize size = {112.f, 42.f});
    int m_styleIndex = 0;
    int m_colorIndex = 0;
    int m_pageIndex = 0;
    float m_intensity = 1.0f;
    std::vector<DecoStyle> m_styles;
    std::vector<CCMenuItemSpriteExtra*> m_styleCards;
    std::vector<CCMenuItemSpriteExtra*> m_colorButtons;
    CCNode* m_container = nullptr;
    CCNode* m_cardArea = nullptr;
    CCNode* m_bottom = nullptr;
    CCLabelBMFont* m_styleName = nullptr;
    CCLabelBMFont* m_styleCount = nullptr;
    CCLabelBMFont* m_intensityLabel = nullptr;
    CCMenu* m_cardMenu = nullptr;
    CCMenu* m_colorMenu = nullptr;
};