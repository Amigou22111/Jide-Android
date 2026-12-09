#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
struct JideStyle {
    char const* name;
    char const* mood;
    ccColor3B primary;
    ccColor3B secondary;
    ccColor3B glow;
    GLubyte glowOpacity;
};

// Each preset has its own palette identity. The set is inspired by the
// contrasting, detailed colour language of classic 1.9-era GD levels.
constexpr JideStyle styles[] = {
    {"BLOODBATH", "Crimson / ember / charcoal", {116, 12, 27}, {238, 62, 48}, {255, 91, 38}, 225},
    {"CATACLYSM", "Burnt copper / ash / gold", {105, 47, 24}, {218, 112, 42}, {255, 176, 76}, 205},
    {"SONIC WAVE", "Deep navy / electric cyan", {10, 34, 78}, {22, 185, 225}, {55, 225, 255}, 225},
    {"ACROPOLIS", "Wine red / antique gold", {83, 24, 49}, {205, 145, 66}, {255, 204, 112}, 195},
    {"POLTERGEIST", "Violet / spectral lilac", {49, 32, 91}, {164, 130, 224}, {211, 190, 255}, 210},
    {"AFTERMATH", "Rust / sandstone / smoke", {91, 48, 34}, {194, 123, 82}, {235, 183, 128}, 190},
    {"NINE CIRCLES", "Hot pink / ultraviolet", {105, 19, 105}, {245, 58, 191}, {255, 111, 223}, 230},
    {"WINDY LANDSCAPE", "Sage / sky / warm stone", {63, 106, 88}, {142, 194, 174}, {205, 236, 210}, 175},
    {"ARTIFICIAL ASCENT", "Pearl / ice / muted gold", {93, 107, 116}, {204, 211, 198}, {255, 225, 160}, 185},
    {"SUPERSONIC", "Acid lime / graphite", {75, 107, 28}, {184, 225, 68}, {218, 255, 96}, 205},
    {"FUTURE FUNK", "Lavender / coral / cream", {116, 83, 151}, {237, 142, 157}, {255, 205, 178}, 190},
    {"BLACK BLIZZARD", "Obsidian / silver / cold blue", {30, 37, 53}, {145, 169, 190}, {193, 225, 255}, 215},
    {"AQUAMARINE", "Ocean teal / sea glass", {18, 102, 105}, {82, 205, 181}, {163, 255, 224}, 205},
    {"AURORA", "Pine / emerald / polar light", {24, 76, 67}, {66, 185, 139}, {156, 239, 195}, 195},
    {"SAKUPEN HELL", "Plum / scarlet / pale flame", {75, 22, 57}, {190, 49, 77}, {255, 137, 108}, 220},
    {"GLACIER", "Glacial blue / frost", {44, 104, 139}, {137, 211, 226}, {215, 250, 255}, 200}
};
constexpr size_t styleCount = sizeof(styles) / sizeof(styles[0]);
size_t currentStyle = 0;

CCLabelBMFont* makeLabel(char const* value, float scale, ccColor3B color) {
    auto out = CCLabelBMFont::create(value, "bigFont.fnt");
    if (out) {
        out->setScale(scale);
        out->setColor(color);
    }
    return out;
}

CCNode* makeEclipseIcon() {
    auto root = CCNode::create();
    if (!root) return nullptr;
    root->setContentSize({42.f, 42.f});
    auto art = CCDrawNode::create();
    if (!art) return root;
    art->drawDot({21.f, 21.f}, 18.f, {0.12f, 0.72f, 0.72f, 1.f});
    art->drawDot({28.f, 26.f}, 15.f, {0.035f, 0.055f, 0.095f, 1.f});
    art->drawDot({10.f, 10.f}, 2.2f, {0.55f, 0.95f, 0.9f, 1.f});
    root->addChild(art);
    return root;
}

void addText(CCNode* parent, char const* value, float x, float y, float scale, ccColor3B color) {
    if (!parent) return;
    auto text = makeLabel(value, scale, color);
    if (!text) return;
    text->setPosition({x, y});
    parent->addChild(text);
}

void addSwatch(CCNode* parent, ccColor3B color, float x, float y) {
    if (!parent) return;
    auto dots = CCDrawNode::create();
    if (!dots) return;
    dots->drawDot({0.f, 0.f}, 6.f, {
        color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f
    });
    dots->setPosition({x, y});
    parent->addChild(dots, 5);
}
}

class $modify(JideEditorUI, EditorUI) {
    struct Fields {
        CCLayerColor* panel = nullptr;
        CCLabelBMFont* name = nullptr;
        CCLabelBMFont* mood = nullptr;
        CCMenu* controls = nullptr;
        CCMenuItemSpriteExtra* toggle = nullptr;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto size = CCDirector::sharedDirector()->getWinSize();

        // Compact floating eclipse button: always available, never takes over
        // the editor toolbar.
        auto toggleMenu = CCMenu::create();
        auto eclipse = makeEclipseIcon();
        if (toggleMenu && eclipse) {
            m_fields->toggle = CCMenuItemSpriteExtra::create(
                eclipse, this, menu_selector(JideEditorUI::onTogglePanel)
            );
            if (m_fields->toggle) {
                m_fields->toggle->setID("jide-eclipse-toggle"_spr);
                toggleMenu->addChild(m_fields->toggle);
                toggleMenu->setPosition({size.width - 34.f, size.height * 0.52f});
                addChild(toggleMenu, 1200);
            }
        }

        // Style Studio panel.
        constexpr float panelW = 270.f;
        constexpr float panelH = 174.f;
        auto panel = CCLayerColor::create({7, 12, 23, 246}, panelW, panelH);
        if (!panel) return true;
        panel->setPosition({size.width - panelW - 48.f, (size.height - panelH) * 0.5f});
        panel->setID("jide-style-studio"_spr);
        addChild(panel, 1100);
        m_fields->panel = panel;

        auto topLine = CCLayerColor::create({57, 201, 190, 255}, panelW, 2.f);
        if (topLine) {
            topLine->setPosition({0.f, panelH - 2.f});
            panel->addChild(topLine);
        }
        auto bottomLine = CCLayerColor::create({30, 55, 73, 255}, panelW, 1.f);
        if (bottomLine) {
            bottomLine->setPosition({0.f, 0.f});
            panel->addChild(bottomLine);
        }

        addText(panel, "JIDE  /  STYLE STUDIO", 14.f, 151.f, 0.42f, {157, 238, 225});
        addText(panel, "EDITOR PALETTES", 14.f, 134.f, 0.25f, {108, 139, 162});

        m_fields->name = makeLabel(styles[currentStyle].name, 0.55f, {245, 248, 255});
        if (m_fields->name) {
            m_fields->name->setAnchorPoint({0.f, 0.5f});
            m_fields->name->setPosition({18.f, 94.f});
            panel->addChild(m_fields->name, 3);
        }
        m_fields->mood = makeLabel(styles[currentStyle].mood, 0.27f, {145, 166, 184});
        if (m_fields->mood) {
            m_fields->mood->setAnchorPoint({0.f, 0.5f});
            m_fields->mood->setPosition({18.f, 74.f});
            panel->addChild(m_fields->mood, 3);
        }

        auto swatches = CCNode::create();
        if (swatches) {
            swatches->setID("jide-swatches"_spr);
            addSwatch(swatches, styles[currentStyle].primary, 22.f, 49.f);
            addSwatch(swatches, styles[currentStyle].secondary, 43.f, 49.f);
            addSwatch(swatches, styles[currentStyle].glow, 64.f, 49.f);
            panel->addChild(swatches, 5);
        }
        addText(panel, "MAIN", 22.f, 31.f, 0.20f, {119, 142, 160});
        addText(panel, "DETAIL", 43.f, 31.f, 0.20f, {119, 142, 160});
        addText(panel, "GLOW", 64.f, 31.f, 0.20f, {119, 142, 160});

        auto controls = CCMenu::create();
        if (controls) {
            auto prev = CCMenuItemSpriteExtra::create(
                makeLabel("<", 0.48f, {185, 207, 220}),
                this, menu_selector(JideEditorUI::onPrevious)
            );
            auto next = CCMenuItemSpriteExtra::create(
                makeLabel(">", 0.48f, {185, 207, 220}),
                this, menu_selector(JideEditorUI::onNext)
            );
            auto apply = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("APPLY TO SELECTION", 116, 0, 0.55f, true,
                    "goldFont.fnt", "GJ_button_01.png", 22.f),
                this, menu_selector(JideEditorUI::onApply)
            );
            if (prev && next && apply) {
                prev->setPosition({22.f, 12.f});
                next->setPosition({248.f, 12.f});
                apply->setPosition({135.f, 12.f});
                controls->addChild(prev);
                controls->addChild(next);
                controls->addChild(apply);
                controls->setContentSize({panelW, panelH});
                controls->setAnchorPoint({0.f, 0.f});
                controls->setPosition(panel->getPosition());
                addChild(controls, 1101);
                m_fields->controls = controls;
            }
        }

        panel->setVisible(false);
        if (m_fields->controls) m_fields->controls->setVisible(false);
        return true;
    }

    void refreshStyle() {
        auto const& style = styles[currentStyle];
        if (m_fields->name) m_fields->name->setString(style.name);
        if (m_fields->mood) m_fields->mood->setString(style.mood);

        // Rebuild only the three preview dots.
        if (m_fields->panel) {
            if (auto old = m_fields->panel->getChildByID("jide-swatches"_spr)) {
                old->removeFromParentAndCleanup(true);
            }
            auto swatches = CCNode::create();
            if (swatches) {
                swatches->setID("jide-swatches"_spr);
                addSwatch(swatches, style.primary, 22.f, 49.f);
                addSwatch(swatches, style.secondary, 43.f, 49.f);
                addSwatch(swatches, style.glow, 64.f, 49.f);
                m_fields->panel->addChild(swatches, 5);
            }
        }
    }

    void onTogglePanel(CCObject*) {
        if (!m_fields->panel) return;
        bool show = !m_fields->panel->isVisible();
        m_fields->panel->setVisible(show);
        if (m_fields->controls) m_fields->controls->setVisible(show);
    }

    void onPrevious(CCObject*) {
        currentStyle = (currentStyle + styleCount - 1) % styleCount;
        refreshStyle();
    }

    void onNext(CCObject*) {
        currentStyle = (currentStyle + 1) % styleCount;
        refreshStyle();
    }

    void onApply(CCObject*) {
        auto selected = getSelectedObjects();
        if (!selected || selected->count() == 0) {
            if (!m_selectedObject) {
                FLAlertLayer::create("Jide", "Select objects in the editor first.", "OK")->show();
                return;
            }
            selected = CCArray::create();
            selected->addObject(m_selectedObject);
        }

        auto const& style = styles[currentStyle];
        unsigned int changed = 0;
        for (unsigned int i = 0; i < selected->count(); ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;

            // Set the actual object colours, child/detail tint and glow, then
            // refresh the editor representation so the change is visible.
            auto mainColor = (i % 2 == 0) ? style.primary : style.secondary;
            auto detailColor = (i % 2 == 0) ? style.secondary : style.primary;
            object->setObjectColor(mainColor);
            object->setChildColor(detailColor);
            object->setGlowColor(style.glow);
            object->setGlowOpacity(style.glowOpacity);
            object->updateObjectEditorColor();
            ++changed;
        }

        if (changed == 0) {
            FLAlertLayer::create("Jide", "No compatible objects were found in the selection.", "OK")->show();
            return;
        }

        FLAlertLayer::create(
            "Jide",
            fmt::format("{} applied to {} object(s).", style.name, changed),
            "OK"
        )->show();
    }
};
