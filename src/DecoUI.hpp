#pragma once
#include <Geode/Geode.hpp>
#include "DecoStyle.hpp"
#include <vector>
using namespace geode::prelude;

class DecoUI : public CCLayer {
public:
    static DecoUI* create();
    bool init() override;
    void onClose(CCObject*);
    void onTopButton(CCObject*);
    void onStyleCard(CCObject*);
    void onColor(CCObject*);
    void onPreview(CCObject*);
    void onDecorate(CCObject*);
    void onIntensity(CCObject*);\n    void onAmbience(CCObject*);\n    void onSync(CCObject*);\n    void refreshEffectButtons();\n    bool m_ambienceOn = true;\n    bool m_syncOn = true;
private:
    CCNode* m_container = nullptr;
    CCMenu* m_gridMenu = nullptr;
    CCMenu* m_paletteMenu = nullptr;
    geode::Label* m_nameLabel = nullptr;
    geode::Label* m_countLabel = nullptr;
    geode::Label* m_intensityLabel = nullptr;
    std::vector<DecoStyle> m_styles;
    int m_styleIndex = 0;
    int m_colorIndex = 0;
    float m_intensity = 1.0f;
    void buildGrid();
    void buildBottom();
    void updateBottom();
};
