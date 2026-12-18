#pragma once
#include <Geode/Geode.hpp>
using namespace geode::prelude;

class DecoUI : public CCLayer {
public:
    static DecoUI* create();
    bool init() override;
    void onClose(CCObject*);
    void onToggleFixed(CCObject*);
    void onPreview(CCObject*);
    void onApply(CCObject*);
    void onCancel(CCObject*);
    void onStyle(CCObject*);
    bool ccTouchBegan(CCTouch*, CCEvent*) override;
    void ccTouchMoved(CCTouch*, CCEvent*) override;
    void ccTouchEnded(CCTouch*, CCEvent*) override;
    void registerWithTouchDispatcher() override;
private:
    bool m_dragging = false;
    CCPoint m_dragOffset;
    CCLayerColor* m_bg = nullptr;
    bool m_previewOn = false;
    int m_styleIndex = 0;
};