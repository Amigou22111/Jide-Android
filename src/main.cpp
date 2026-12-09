#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
using namespace geode::prelude;

namespace {
struct JideStyle {
    char const* name;
    char const* description;
    ccColor3B primary, secondary, glow;
    GLubyte glowOpacity;
};
constexpr JideStyle styles[] = {
    {"COSMOS", "Violet / cyan space", {112,82,220}, {55,190,255}, {155,110,255}, 190},
    {"ANNIHILATED", "Red / orange contrast", {225,70,100}, {255,145,65}, {255,65,110}, 210},
    {"NINE CIRCLES", "Neon pink", {255,55,190}, {255,125,225}, {255,35,175}, 230},
    {"ANTARCTIC", "Ice blue / white", {95,205,255}, {190,245,255}, {70,170,255}, 200},
    {"TECH", "Mint / electric blue", {70,230,190}, {90,150,255}, {50,255,205}, 190},
    {"NEBULA", "Purple / magenta", {150,75,235}, {245,90,210}, {180,65,255}, 205},
    {"SOLAR", "Gold / orange", {255,185,55}, {255,105,45}, {255,165,55}, 210},
        {"AQUAMARINE","Deep ocean teal and luminous seafoam",{25,180,165},{145,245,220},{40,255,220},220},
    {"ABYSS","Midnight navy and cold blue",{18,38,86},{55,130,220},{35,105,255},230},
    {"BLOODBATH","Dark crimson and ember red",{125,12,28},{235,45,55},{255,35,25},235},
    {"AURORA","Emerald, cyan and violet northern lights",{45,220,150},{85,155,255},{170,95,255},215},
    {"SAKURA","Cherry blossom pink and pearl",{245,145,185},{255,220,230},{255,115,190},200},
    {"VOLCANIC","Molten amber and lava orange",{255,95,25},{255,190,55},{255,65,10},235},
    {"PHANTOM","Spectral silver and violet",{105,105,145},{195,185,235},{145,125,255},180},
    {"VERDANT","Forest green and bioluminescent lime",{25,105,65},{145,225,95},{95,255,105},205},
    {"TWILIGHT","Dusk purple, rose and fading blue",{95,65,155},{220,105,155},{115,115,255},210},
    {"GLACIER","Glacial turquoise and frost",{85,190,215},{215,250,255},{95,220,255},220}
};
constexpr size_t styleCount = sizeof(styles) / sizeof(styles[0]);
size_t currentStyle = 0;
CCLabelBMFont* label(char const* value, float scale) {
    auto out = CCLabelBMFont::create(value, "bigFont.fnt");
    if (out) out->setScale(scale);
    return out;
}
}

class JideLauncherLayer : public CCLayer {
public:
    static JideLauncherLayer* create() {
        auto ret = new JideLauncherLayer();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
    bool init() override {
        if (!CCLayer::init()) return false;
        auto s = CCDirector::sharedDirector()->getWinSize();
        auto shade = CCLayerColor::create({0,0,0,190});
        shade->setContentSize(s);
        addChild(shade);
        auto panel = CCLayerColor::create({13,17,31,250}, 330.f, 220.f);
        panel->setPosition({(s.width-330.f)/2.f,(s.height-220.f)/2.f});
        addChild(panel);
        auto addText = [this](char const* t, float x, float y, float scale, ccColor3B c) {
            auto n = label(t, scale);
            if (n) { n->setColor(c); n->setPosition({x,y}); addChild(n, 2); }
        };
        addText("JIDE LAUNCHER",s.width/2,s.height/2+82,0.68f,{155,135,255});
        addText("MOD HUB  /  ANDROID",s.width/2,s.height/2+61,0.31f,{145,165,195});
        addText("JIDE DECOR",s.width/2,s.height/2+28,0.50f,{110,220,255});
        addText("Editor styling module  -  installed",s.width/2,s.height/2+9,0.30f,{195,205,225});
        addText("JIDE EFFECTS",s.width/2,s.height/2-25,0.48f,{190,145,255});
        addText("Visual effects module  -  planned",s.width/2,s.height/2-44,0.30f,{145,155,180});
        addText("JIDE PACKS",s.width/2,s.height/2-77,0.48f,{190,145,255});
        addText("Decoration template packs  -  planned",s.width/2,s.height/2-96,0.30f,{145,155,180});
        addText("INSTALL CATALOG IS NOT CONNECTED YET",s.width/2,s.height/2-163,0.24f,{105,115,140});
        auto menu = CCMenu::create();
        auto closeLabel = label("CLOSE",0.42f);
        if (menu && closeLabel) {
            auto close = CCMenuItemSpriteExtra::create(closeLabel,this,menu_selector(JideLauncherLayer::onClose));
            menu->addChild(close);
            menu->setPosition({s.width/2,s.height/2-137});
            addChild(menu,3);
        }
        return true;
    }
    void onClose(CCObject*) { removeFromParentAndCleanup(true); }
};

class $modify(JideMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = getChildByID("bottom-menu");
        if (!menu) return true;
        auto text = CCLabelBMFont::create("JIDE", "goldFont.fnt");
        if (!text) return true;
        text->setScale(0.42f);
        auto btn = CCMenuItemSpriteExtra::create(text,this,menu_selector(JideMenuLayer::onJideLauncher));
        if (!btn) return true;
        btn->setID("jide-launcher-button"_spr);
        menu->addChild(btn);
        menu->updateLayout();
        return true;
    }
    void onJideLauncher(CCObject*) {
        if (auto layer = JideLauncherLayer::create()) addChild(layer,10000);
    }
};

class $modify(JideEditorUI, EditorUI) {
    struct Fields { CCLabelBMFont* style = nullptr; CCLabelBMFont* description = nullptr; };
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto s = CCDirector::sharedDirector()->getWinSize();
        auto panel = CCLayerColor::create({12,16,31,230},188.f,96.f);
        if (!panel) return true;
        panel->setPosition({s.width-202.f,s.height-124.f});
        panel->setID("jide-editor-panel"_spr);
        addChild(panel,900);
        auto title = label("JIDE STYLES",0.38f);
        if (title) { title->setColor({155,135,255}); title->setPosition({94,80}); panel->addChild(title); }
        m_fields->style = label(styles[currentStyle].name,0.43f);
        m_fields->description = label(styles[currentStyle].description,0.25f);
        if (m_fields->style) { m_fields->style->setColor({255,255,255}); m_fields->style->setPosition({94,60}); panel->addChild(m_fields->style); }
        if (m_fields->description) { m_fields->description->setColor({165,180,205}); m_fields->description->setPosition({94,43}); panel->addChild(m_fields->description); }
        auto menu = CCMenu::create();
        auto prevText = label("<",0.48f), nextText = label(">",0.48f), applyText = label("APPLY",0.42f);
        if (!menu || !prevText || !nextText || !applyText) return true;
        auto prev = CCMenuItemSpriteExtra::create(prevText,this,menu_selector(JideEditorUI::onPrevious));
        auto next = CCMenuItemSpriteExtra::create(nextText,this,menu_selector(JideEditorUI::onNext));
        auto apply = CCMenuItemSpriteExtra::create(applyText,this,menu_selector(JideEditorUI::onApply));
        if (!prev || !next || !apply) return true;
        prev->setPosition({48,60}); next->setPosition({140,60}); apply->setPosition({94,17});
        menu->addChild(prev); menu->addChild(next); menu->addChild(apply);
        menu->setPosition(panel->getPosition()); menu->setContentSize(panel->getContentSize());
        addChild(menu,1001);
        return true;
    }
    void refresh() {
        if (m_fields->style) m_fields->style->setString(styles[currentStyle].name);
        if (m_fields->description) m_fields->description->setString(styles[currentStyle].description);
    }
    void onPrevious(CCObject*) { currentStyle=(currentStyle+styleCount-1)%styleCount; refresh(); }
    void onNext(CCObject*) { currentStyle=(currentStyle+1)%styleCount; refresh(); }
    void onApply(CCObject*) {
        auto selected=getSelectedObjects();
        if ((!selected || !selected->count()) && m_selectedObject) selected=CCArray::createWithObject(m_selectedObject);
        if (!selected || !selected->count()) {
            FLAlertLayer::create("Jide","Select one or more objects first.","OK")->show(); return;
        }
        auto const& st=styles[currentStyle]; unsigned int changed=0;
        for (unsigned int i=0;i<selected->count();++i) {
            auto obj=typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!obj) continue;
            obj->setObjectColor(i%2==0?st.primary:st.secondary);
            obj->setGlowColor(st.glow); obj->setGlowOpacity(st.glowOpacity); ++changed;
        }
        FLAlertLayer::create("Jide",fmt::format("Applied {} palette to {} object(s).",st.name,changed),"OK")->show();
    }
};
