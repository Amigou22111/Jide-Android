#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
struct JideStyle {
    char const* name;
    cocos2d::ccColor3B primary;
    cocos2d::ccColor3B secondary;
    cocos2d::ccColor3B glow;
    GLubyte glowOpacity;
};

constexpr JideStyle styles[] = {
    {"COSMOS",       {112, 82, 220}, {55, 190, 255},  {155, 110, 255}, 190},
    {"ANNIHILATED",  {225, 70, 100}, {255, 145, 65},  {255, 65, 110}, 210},
    {"NINE CIRCLES", {255, 55, 190}, {255, 125, 225}, {255, 35, 175}, 230},
    {"ANTARCTIC",    {95, 205, 255}, {190, 245, 255}, {70, 170, 255}, 200},
    {"TECH",         {70, 230, 190}, {90, 150, 255},  {50, 255, 205}, 190}
};

constexpr size_t styleCount = sizeof(styles) / sizeof(styles[0]);
size_t currentStyle = 0;
}

class $modify(JideEditorUI, EditorUI) {
    struct Fields {
        CCLabelBMFont* jideStyleLabel = nullptr;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
        auto menu = cocos2d::CCMenu::create();
        if (!menu) return true;

        auto prevLabel = cocos2d::CCLabelBMFont::create("<", "bigFont.fnt");
        auto nextLabel = cocos2d::CCLabelBMFont::create(">", "bigFont.fnt");
        auto applyLabel = cocos2d::CCLabelBMFont::create("APPLY", "bigFont.fnt");
        m_fields->jideStyleLabel = cocos2d::CCLabelBMFont::create(styles[currentStyle].name, "goldFont.fnt");

        if (!prevLabel || !nextLabel || !applyLabel || !m_fields->jideStyleLabel) return true;

        prevLabel->setScale(0.42f);
        nextLabel->setScale(0.42f);
        applyLabel->setScale(0.36f);
        m_fields->jideStyleLabel->setScale(0.34f);

        auto prev = CCMenuItemSpriteExtra::create(
            prevLabel, this, menu_selector(JideEditorUI::onJidePrevious)
        );
        auto next = CCMenuItemSpriteExtra::create(
            nextLabel, this, menu_selector(JideEditorUI::onJideNext)
        );
        auto apply = CCMenuItemSpriteExtra::create(
            applyLabel, this, menu_selector(JideEditorUI::onJideApply)
        );

        if (!prev || !next || !apply) return true;

        prev->setPosition({-52.f, 0.f});
        next->setPosition({52.f, 0.f});
        apply->setPosition({0.f, -27.f});
        m_fields->jideStyleLabel->setPosition({0.f, 24.f});

        menu->addChild(prev);
        menu->addChild(next);
        menu->addChild(apply);
        menu->addChild(m_fields->jideStyleLabel);
        menu->setPosition({winSize.width - 92.f, winSize.height - 70.f});
        menu->setID("jide-menu"_spr);
        addChild(menu, 1000);
        return true;
    }

    void updateJideStyleLabel() {
        if (m_fields->jideStyleLabel) {
            m_fields->jideStyleLabel->setString(styles[currentStyle].name);
        }
    }

    void onJidePrevious(CCObject*) {
        currentStyle = (currentStyle + styleCount - 1) % styleCount;
        updateJideStyleLabel();
    }

    void onJideNext(CCObject*) {
        currentStyle = (currentStyle + 1) % styleCount;
        updateJideStyleLabel();
    }

    void onJideApply(CCObject*) {
        auto selected = getSelectedObjects();
        if ((!selected || selected->count() == 0) && m_selectedObject) {
            selected = cocos2d::CCArray::createWithObject(m_selectedObject);
        }

        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Jide", "Select one or more objects in the editor first.", "OK")->show();
            return;
        }

        auto const& style = styles[currentStyle];
        unsigned int changed = 0;

        for (unsigned int i = 0; i < selected->count(); ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;

            auto color = (i % 2 == 0) ? style.primary : style.secondary;
            object->setObjectColor(color);
            object->setGlowColor(style.glow);
            object->setGlowOpacity(style.glowOpacity);
            ++changed;
        }

        FLAlertLayer::create(
            "Jide",
            fmt::format("Applied {} style to {} selected object(s).", style.name, changed),
            "OK"
        )->show();
    }
};
