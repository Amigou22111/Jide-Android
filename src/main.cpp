#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
struct Palette {
    char const* name;
    cocos2d::ccColor3B color;
};

constexpr Palette palettes[] = {
    {"Cosmos",       {112, 82, 220}},
    {"Annihilated",  {225, 70, 100}},
    {"Nine Circles", {255, 55, 190}},
    {"Antarctic",    {95, 205, 255}},
    {"Tech",         {70, 230, 190}}
};
size_t currentPalette = 0;
}

class $modify(JideEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto size = cocos2d::CCDirector::sharedDirector()->getWinSize();
        auto menu = cocos2d::CCMenu::create();
        auto label = cocos2d::CCLabelBMFont::create("JIDE", "bigFont.fnt");
        if (!menu || !label) return true;

        label->setScale(0.42f);
        auto item = CCMenuItemSpriteExtra::create(
            label, this, menu_selector(JideEditorUI::onJideApply)
        );
        if (!item) return true;

        menu->addChild(item);
        menu->setPosition({size.width - 34.f, size.height - 82.f});
        menu->setID("jide-menu"_spr);
        addChild(menu, 1000);
        return true;
    }

    void onJideApply(CCObject*) {
        auto selected = getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Jide", "Select objects in the editor first.", "OK")->show();
            return;
        }

        auto const& palette = palettes[currentPalette];
        unsigned int changed = 0;
        for (unsigned int i = 0; i < selected->count(); ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;
            object->setColor(palette.color);
            ++changed;
        }

        FLAlertLayer::create(
            "Jide",
            fmt::format("Applied {} palette to {} selected object(s).", palette.name, changed),
            "OK"
        )->show();
        currentPalette = (currentPalette + 1) % (sizeof(palettes) / sizeof(palettes[0]));
    }
};
