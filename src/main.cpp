#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_set>

using namespace geode::prelude;

namespace {
struct JideStyle {
    char const* name;
    char const* family;
    char const* description;
    ccColor3B main;
    ccColor3B detail;
    ccColor3B accent;
    int motif; // 0 orbital, 1 angular, 2 organic, 3 grid, 4 crystalline, 5 minimal
};

constexpr JideStyle STYLES[] = {
    {"COSMOS", "ATMOSPHERIC", "Orbital rings, distant particles and soft light", {34, 39, 93}, {91, 104, 196}, {164, 184, 255}, 0},
    {"VOIDLINE", "DARK / MINIMAL", "Thin framing, broken lines and sparse accents", {25, 29, 42}, {88, 98, 119}, {183, 199, 222}, 5},
    {"CIRCUIT", "TECH / MECHANICAL", "Layered rails, nodes and precise geometry", {20, 66, 75}, {44, 153, 166}, {121, 239, 222}, 3},
    {"FRACTURE", "ANGULAR / CONTRAST", "Sharp shards, offset edges and hard highlights", {83, 29, 62}, {186, 55, 107}, {255, 142, 183}, 1},
    {"AURORA", "SOFT / LUMINOUS", "Flowing accents and scattered light points", {25, 76, 69}, {70, 165, 133}, {165, 255, 214}, 2},
    {"GLACIER", "CRYSTALLINE", "Cold facets, clean outlines and icy highlights", {31, 76, 112}, {89, 160, 205}, {190, 239, 255}, 4},
    {"AQUAMARINE", "OCEANIC", "Layered sea-glass details and flowing light", {18, 83, 91}, {42, 163, 159}, {143, 244, 224}, 2},
    {"EMBER", "WARM / TEXTURED", "Dense accents, sparks and warm edge lighting", {91, 43, 29}, {187, 87, 47}, {255, 185, 105}, 1},
    {"MONOLITH", "ARCHITECTURAL", "Heavy framing, repeated panels and hard corners", {48, 53, 61}, {118, 128, 139}, {216, 225, 232}, 3},
    {"HALO", "CELESTIAL", "Circular motifs, halos and balanced spacing", {72, 49, 104}, {151, 110, 198}, {229, 203, 255}, 0}
};
constexpr size_t STYLE_COUNT = sizeof(STYLES) / sizeof(STYLES[0]);
size_t g_style = 0;

std::string num(float v) {
    auto s = fmt::format("{:.2f}", v);
    while (s.size() && s.back() == '0') s.pop_back();
    if (s.size() && s.back() == '.') s.pop_back();
    return s == "-0" ? "0" : s;
}
struct Deco {
    int id;
    float x, y, rot, sx, sy;
    int z;
};
void push(std::vector<Deco>& out, int id, float x, float y, float rot=0.f, float sx=1.f, float sy=1.f, int z=0) {
    out.push_back({id,x,y,rot,sx,sy,z});
}
std::string serialize(std::vector<Deco> const& items) {
    std::string s;
    for (auto const& d : items) {
        s += fmt::format("1,{},2,{},3,{},6,{},24,{},128,{},129,{};",
            d.id, num(d.x), num(d.y), num(d.rot), d.z, num(d.sx), num(d.sy));
    }
    return s;
}

// Each family has a different construction grammar; this is geometry placement,
// not a palette-only tint operation.
std::vector<Deco> buildDecoration(CCArray* selected, JideStyle const& st) {
    std::vector<Deco> out;
    if (!selected) return out;

    // Build an occupancy map first. Adjacent selected blocks are treated as
    // one surface, so the generator decorates exposed edges instead of
    // scattering unrelated objects through the selection.
    constexpr float CELL = 30.f;
    auto key = [](int x, int y) -> long long {
        return (static_cast<long long>(x) << 32) ^ static_cast<unsigned int>(y);
    };
    std::unordered_set<long long> occupied;
    struct Block { float x, y, w, h; int gx, gy; };
    std::vector<Block> blocks;
    blocks.reserve(selected->count());

    for (auto raw : CCArrayExt<GameObject*>(selected)) {
        if (!raw || raw->m_isTrigger || raw->m_isDecoration || raw->m_isDecoration2 || raw->m_isNoTouch) continue;
        auto rect = raw->getObjectRect();
        auto p = raw->getPosition();
        float w = std::max(CELL, rect.size.width);
        float h = std::max(CELL, rect.size.height);
        float cx = (rect.size.width > 0.f && rect.size.height > 0.f)
            ? rect.origin.x + rect.size.width * .5f : p.x;
        float cy = (rect.size.width > 0.f && rect.size.height > 0.f)
            ? rect.origin.y + rect.size.height * .5f : p.y;
        int gx = static_cast<int>(std::round(cx / CELL));
        int gy = static_cast<int>(std::round(cy / CELL));
        blocks.push_back({cx,cy,w,h,gx,gy});
        occupied.insert(key(gx,gy));
    }
    if (blocks.empty()) return out;

    // Stable ordering makes the same selection produce the same composition
    // on Android and Windows.
    std::sort(blocks.begin(), blocks.end(), [](Block const& a, Block const& b) {
        return a.gx != b.gx ? a.gx < b.gx : a.gy < b.gy;
    });

    for (size_t i = 0; i < blocks.size() && out.size() < 1400; ++i) {
        auto const& b = blocks[i];
        float halfW = b.w * .5f;
        float halfH = b.h * .5f;
        float left = b.x-halfW, right=b.x+halfW, bottom=b.y-halfH, top=b.y+halfH;
        bool north = !occupied.contains(key(b.gx,b.gy+1));
        bool south = !occupied.contains(key(b.gx,b.gy-1));
        bool east  = !occupied.contains(key(b.gx+1,b.gy));
        bool west  = !occupied.contains(key(b.gx-1,b.gy));
        float unit = std::clamp(std::min(b.w,b.h)/30.f,.75f,3.f);
        float longScale = std::clamp(b.w/30.f,.8f,4.f);

        // A clean outline follows the actual exposed faces of the selected
        // structure. No interior duplicates are generated.
        if (north) {
            push(out,468,b.x,top,0.f,longScale,1.f,1);
            push(out,st.motif==4 ? 123 : 124,b.x,top+13.f*unit,
                 0.f,.72f*unit,.72f*unit,2);
            if ((i%3)==0) push(out,1887,left+8.f*unit,top+7.f*unit,0.f,.55f,.55f,3);
        }
        if (south) {
            push(out,468,b.x,bottom,180.f,longScale,1.f,1);
            if ((i%4)==1) push(out,41,b.x,bottom-19.f*unit,180.f,.55f*unit,.55f*unit,-1);
        }
        if (east) {
            push(out,468,b.x+halfW,b.y,90.f,1.f,std::clamp(b.h/30.f,.8f,4.f),1);
            if ((i%2)==0) push(out,125,right+11.f*unit,b.y,90.f,.72f,.72f,2);
        }
        if (west) {
            push(out,468,b.x-halfW,b.y,270.f,1.f,std::clamp(b.h/30.f,.8f,4.f),1);
            if ((i%2)==1) push(out,126,left-11.f*unit,b.y,270.f,.72f,.72f,2);
        }

        // Distinct style language: repeated corner anchors, mechanical
        // hardware, crystalline shards, or orbital accents.
        if (st.motif==0) {
            if (north && east) push(out,1888,right+4.f,top+4.f,0.f,.62f,.62f,3);
            if (south && west) push(out,1887,left-4.f,bottom-4.f,0.f,.5f,.5f,3);
        } else if (st.motif==1 || st.motif==4) {
            if (north && west) push(out,123,left-5.f,top+5.f,315.f,.62f,.62f,3);
            if (south && east) push(out,123,right+5.f,bottom-5.f,135.f,.62f,.62f,3);
        } else if (st.motif==2) {
            if (north) push(out,1887,b.x+((i%2)?9.f:-9.f),top+20.f*unit,0.f,.45f,.45f,3);
        } else if (st.motif==3 || st.motif==5) {
            if (north && west) push(out,151,left-5.f,top+5.f,0.f,.45f,.9f,2);
            if (south && east) push(out,151,right+5.f,bottom-5.f,90.f,.45f,.9f,2);
        }

        if (out.size() >= 1400) break;
    }
    return out;
}

CCLabelBMFont* label(char const* text, float scale, ccColor3B color) {
    auto l = CCLabelBMFont::create(text, "bigFont.fnt");
    if (l) { l->setScale(scale); l->setColor(color); }
    return l;
}
void addText(CCNode* n, char const* s, float x, float y, float scale, ccColor3B c) {
    if (auto l=label(s,scale,c)) { l->setAnchorPoint({0.f,.5f}); l->setPosition({x,y}); n->addChild(l); }
}
}

class $modify(JideEditorUI, EditorUI) {
    struct Fields {
        CCLayerColor* panel = nullptr;
        CCMenu* controls = nullptr;
        CCMenu* toggleMenu = nullptr;
        CCLabelBMFont* styleName = nullptr;
        CCLabelBMFont* family = nullptr;
        CCLabelBMFont* description = nullptr;
        CCDrawNode* preview = nullptr;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto toggle = CCMenu::create();
        auto circle = CCDrawNode::create();
        // CCDrawNode does not infer its bounds from drawDot/drawSegment.
        // Without an explicit size the menu item has a zero-sized hitbox.
        circle->setContentSize({44.f, 44.f});
        circle->drawDot({22,22},20,{.035f,.075f,.105f,.98f});
        circle->drawDot({22,22},17,{.07f,.15f,.19f,.98f});
        circle->drawSegment({22,7},{22,37},1.5f,{.25f,.85f,.78f,1.f});
        circle->drawSegment({7,22},{37,22},1.5f,{.25f,.85f,.78f,1.f});
        auto glyph = label("J", .82f, {205,255,246});
        if (glyph) { glyph->setPosition({22,22}); circle->addChild(glyph,2); }
        auto item = CCMenuItemSpriteExtra::create(circle,this,menu_selector(JideEditorUI::onToggle));
        item->setID("jide-toggle"_spr);
        item->setPosition({22.f,22.f});
        toggle->addChild(item);
        toggle->setContentSize({44.f,44.f});
        toggle->setAnchorPoint({0.f,0.f});
        toggle->setPosition({win.width-58.f, win.height*.52f-22.f});
        addChild(toggle,1200);
        m_fields->toggleMenu = toggle;

        constexpr float W=360.f, H=280.f;
        auto panel=CCLayerColor::create({8,13,23,250},W,H);
        panel->setContentSize({W,H});
        float uiScale = std::min(1.f, (win.width-24.f)/W);
        panel->setScale(uiScale);
        panel->setPosition({std::max(12.f,win.width-W*uiScale-68.f),(win.height-H*uiScale)*.5f});
        panel->setID("jide-studio-panel"_spr);
        addChild(panel,1190);
        m_fields->panel=panel;

        auto top=CCLayerColor::create({50,203,185,255},W,3.f);
        top->setPosition({0,H-3}); panel->addChild(top);
        auto side=CCLayerColor::create({23,61,72,255},3.f,H);
        panel->addChild(side);
        auto header=CCLayerColor::create({13,23,34,255},W-3.f,54.f);
        header->setPosition({3,H-57.f}); panel->addChild(header);
        addText(panel,"JIDE",18,252,.58f,{232,250,248});
        addText(panel,"DECORATION STUDIO",88,252,.30f,{111,221,207});
        addText(panel,"OFFLINE GENERATOR  /  10 BUILT-IN STYLES",18,230,.22f,{111,137,157});

        auto section=CCLayerColor::create({13,22,33,255},W-32.f,82.f);
        section->setPosition({16,160}); panel->addChild(section);
        auto accent=CCLayerColor::create({35,179,164,255},3.f,54.f);
        accent->setPosition({16,174}); panel->addChild(accent);
        m_fields->styleName=label(STYLES[g_style].name,.76f,{245,249,255});
        if(m_fields->styleName){m_fields->styleName->setAnchorPoint({0,0.5f});m_fields->styleName->setPosition({29,216});panel->addChild(m_fields->styleName);}
        m_fields->family=label(STYLES[g_style].family,.27f,{101,220,204});
        if(m_fields->family){m_fields->family->setAnchorPoint({0,0.5f});m_fields->family->setPosition({29,192});panel->addChild(m_fields->family);}
        m_fields->description=label(STYLES[g_style].description,.235f,{172,188,203});
        if(m_fields->description){m_fields->description->setAnchorPoint({0,0.5f});m_fields->description->setPosition({29,171});panel->addChild(m_fields->description);}
        addText(panel,"LIVE STYLE PREVIEW",18,146,.23f,{111,221,207});

        auto preview=CCDrawNode::create();
        preview->drawRect(CCRect(0,0,296,62), {.035f,.065f,.095f,.95f}, 1.f, {.12f,.25f,.31f,.8f});
        preview->drawSegment({16,31},{280,31},1.4f,{.20f,.30f,.38f,1});
        preview->drawSegment({30,17},{30,45},1.2f,{.22f,.45f,.48f,1});
        preview->drawSegment({266,17},{266,45},1.2f,{.22f,.45f,.48f,1});
        preview->drawDot({30,31},5,{.2f,.75f,.72f,1});
        preview->drawDot({266,31},5,{.2f,.75f,.72f,1});
        preview->setPosition({32,76});
        panel->addChild(preview);
        addText(panel,"SELECT BLOCKS  /  PICK A STYLE  /  BUILD",18,56,.22f,{132,157,174});
        m_fields->preview=preview;
        refresh();

        auto menu=CCMenu::create();
        auto prev=CCMenuItemSpriteExtra::create(label("<",.65f,{205,224,234}),this,menu_selector(JideEditorUI::onPrev));
        auto next=CCMenuItemSpriteExtra::create(label(">",.65f,{205,224,234}),this,menu_selector(JideEditorUI::onNext));
        auto apply=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("BUILD DECORATION",146,0,.62f,true,"goldFont.fnt","GJ_button_01.png",28.f),
            this,menu_selector(JideEditorUI::onApply)
        );
        prev->setPosition({34,24}); next->setPosition({W-34,24}); apply->setPosition({W*.5f,24});
        menu->addChild(prev);menu->addChild(next);menu->addChild(apply);
        // Keep controls in the panel's local coordinate space.
        // A separate menu positioned at panel->getPosition() offsets every
        // button twice on Android and leaves the visible controls unclickable.
        menu->setContentSize({W,H});
        menu->setAnchorPoint({0.f,0.f});
        menu->setPosition({0.f,0.f});
        panel->addChild(menu,20);
        m_fields->controls=menu;
        panel->setVisible(false); menu->setVisible(false);
        return true;
    }

    void refresh() {
        auto const& s=STYLES[g_style];
        if(m_fields->styleName)m_fields->styleName->setString(s.name);
        if(m_fields->family)m_fields->family->setString(s.family);
        if(m_fields->description)m_fields->description->setString(s.description);
        if(m_fields->preview) {
            m_fields->preview->clear();
            m_fields->preview->drawRect(CCRect(0,0,296,62), {.035f,.065f,.095f,.95f}, 1.f, {.12f,.25f,.31f,.8f});
            auto col=[](ccColor3B c){return ccc4f(c.r/255.f,c.g/255.f,c.b/255.f,1.f);};
            auto a=col(s.main), b=col(s.detail), c=col(s.accent);
            auto d=m_fields->preview;
            d->drawSegment({16,31},{280,31},2.f,a);
            d->drawSegment({30,17},{30,45},2.f,b); d->drawSegment({266,17},{266,45},2.f,b);
            d->drawDot({30,31},6,c); d->drawDot({266,31},6,c);
            d->drawDot({148,31},4.f,b); d->drawSegment({148,18},{148,44},1.f,c);
            d->drawDot({94,31},2.5f,c); d->drawDot({202,31},2.5f,c);
        }
    }

    void onToggle(CCObject*) {
        bool show=!m_fields->panel->isVisible();
        m_fields->panel->setVisible(show);
        m_fields->controls->setVisible(show);
    }
    void onPrev(CCObject*) {g_style=(g_style+STYLE_COUNT-1)%STYLE_COUNT;refresh();}
    void onNext(CCObject*) {g_style=(g_style+1)%STYLE_COUNT;refresh();}

    void onApply(CCObject*) {
        auto selected=getSelectedObjects();
        if(!selected || selected->count()==0) {
            FLAlertLayer::create("Jide","Select the blocks or hazards you want to decorate.","OK")->show();
            return;
        }
        auto editor=LevelEditorLayer::get();
        if(!editor) return;
        auto items=buildDecoration(selected,STYLES[g_style]);
        if(items.empty()) {
            FLAlertLayer::create("Jide","No supported gameplay objects were found in the selection.","OK")->show();
            return;
        }
        // Capture the object count before insertion. Some GD builds return an
        // empty array even when createObjectsFromString appended objects.
        auto beforeArray = editor->getAllObjects();
        unsigned beforeCount = beforeArray ? beforeArray->count() : 0;
        auto created=editor->createObjectsFromString(serialize(items),true,true);
        if(!created || created->count()==0) {
            auto afterArray = editor->getAllObjects();
            if(afterArray && afterArray->count() > beforeCount) {
                created = CCArray::create();
                for(unsigned i=beforeCount; i<afterArray->count(); ++i) {
                    if(auto obj=static_cast<GameObject*>(afterArray->objectAtIndex(i)))
                        created->addObject(obj);
                }
            }
        }
        if(!created || created->count()==0) {
            FLAlertLayer::create("Jide","GD did not create any decoration objects. Check that the selected objects are editable blocks.","OK")->show();
            return;
        }
        auto const& st=STYLES[g_style];
        for(auto obj:CCArrayExt<GameObject*>(created)) {
            if(!obj) continue;
            obj->setObjectColor(st.main);
            obj->setChildColor(st.detail);
            obj->setGlowColor(st.accent);
            obj->updateObjectEditorColor();
        }
        editor->addToUndoList(UndoObject::createWithArray(created,UndoCommand::Paste),false);
        deselectAll();
        selectObjects(created,true);
        updateButtons();
        Notification::create(fmt::format("{}: placed {} decor pieces",st.name,created->count()),NotificationIcon::Success)->show();
        m_fields->panel->setVisible(false);
        m_fields->controls->setVisible(false);
    }
};


class $modify(JideMenuLayer, MenuLayer) {
    struct Fields : TextInputDelegate {
        JideMenuLayer* self = nullptr;
        CCLayerColor* panel = nullptr;
        CCTextInputNode* keyInput = nullptr;
        std::string key;
        CCLayerColor* intro = nullptr;
        void textChanged(CCTextInputNode* node) override {
            key = node ? node->getString() : "";
        }
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        m_fields->self = this;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        auto plate = CCLayerColor::create({8, 18, 29, 245}, 94.f, 34.f);
        auto edge = CCLayerColor::create({65, 224, 203, 255}, 2.f, 34.f);
        edge->setPosition({0, 0});
        plate->addChild(edge);
        auto diamond = CCDrawNode::create();
        CCPoint pts[] = {{0,9},{9,18},{18,9},{9,0}};
        diamond->drawPolygon(pts,4,{.22f,.9f,.81f,1.f},1.f,{.55f,1.f,.94f,1.f});
        diamond->setPosition({10,8});
        plate->addChild(diamond);
        auto title = CCLabelBMFont::create("JIDE", "bigFont.fnt");
        title->setScale(.43f);
        title->setAnchorPoint({0, .5f});
        title->setPosition({36,17});
        title->setColor({224,255,249});
        plate->addChild(title);
        auto btn = CCMenuItemSpriteExtra::create(plate, this, menu_selector(JideMenuLayer::onJide));
        menu->addChild(btn);
        menu->setPosition({win.width - 66.f, win.height - 46.f});
        this->addChild(menu, 1000);

        auto panel = CCLayerColor::create({7, 13, 23, 248}, 300.f, 174.f);
        panel->setPosition({(win.width-300.f)*.5f, (win.height-174.f)*.5f});
        panel->setVisible(false);
        panel->setID("jide-key-panel"_spr);
        this->addChild(panel, 1100);
        m_fields->panel = panel;

        auto top = CCLayerColor::create({54, 213, 194, 255}, 300.f, 3.f);
        top->setPosition({0,171}); panel->addChild(top);
        auto h = CCLabelBMFont::create("JIDE  /  ACTIVATION", "bigFont.fnt");
        h->setAnchorPoint({0,.5f}); h->setPosition({18,145}); h->setScale(.48f);
        h->setColor({225,250,247}); panel->addChild(h);
        auto sub = CCLabelBMFont::create("Enter your Jide key", "bigFont.fnt");
        sub->setAnchorPoint({0,.5f}); sub->setPosition({18,116}); sub->setScale(.32f);
        sub->setColor({150,178,191}); panel->addChild(sub);

        auto input = CCTextInputNode::create(258, 28, "JIDE-XXXX-XXXX", "bigFont.fnt");
        input->setPosition({150,82});
        input->setDelegate(m_fields.self());
        input->setString(Mod::get()->getSavedValue<std::string>("activation-key", ""));
        panel->addChild(input);
        m_fields->keyInput = input;

        auto saveMenu = CCMenu::create();
        auto save = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("SAVE KEY", 112, 0, .7f, true, "goldFont.fnt", "GJ_button_01.png", 24.f),
            this, menu_selector(JideMenuLayer::onSaveKey));
        auto close = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("CLOSE", 84, 0, .7f, true, "goldFont.fnt", "GJ_button_04.png", 24.f),
            this, menu_selector(JideMenuLayer::onCloseKey));
        save->setPosition({102,31}); close->setPosition({220,31});
        saveMenu->addChild(save); saveMenu->addChild(close);
        saveMenu->setPosition({0,0}); panel->addChild(saveMenu);
        panel->setScale(.92f);

        if (!Mod::get()->getSavedValue<bool>("hello-shown", false)) {
            auto intro = CCLayerColor::create({5, 10, 18, 245}, win.width, win.height);
            intro->setOpacity(0);
            this->addChild(intro, 2000);
            m_fields->intro = intro;
            auto gem = CCDrawNode::create();
            CCPoint gemPts[] = {{0,25},{25,50},{50,25},{25,0}};
            gem->drawPolygon(gemPts,4,{.12f,.72f,.67f,1.f},2.f,{.62f,1.f,.94f,1.f});
            gem->setPosition({win.width*.5f-25.f, win.height*.58f});
            intro->addChild(gem);
            gem->runAction(CCRepeatForever::create(CCSequence::create(
                CCScaleTo::create(.75f,1.08f), CCScaleTo::create(.75f,1.f), nullptr)));
            auto hello = CCLabelBMFont::create("HELLO", "bigFont.fnt");
            hello->setPosition({win.width*.5f,win.height*.43f});
            hello->setScale(.85f); hello->setColor({238,255,252}); intro->addChild(hello);
            auto brand = CCLabelBMFont::create("J I D E", "bigFont.fnt");
            brand->setPosition({win.width*.5f,win.height*.36f});
            brand->setScale(.42f); brand->setColor({105,224,205}); intro->addChild(brand);
            intro->runAction(CCSequence::create(
                CCFadeTo::create(.28f,255), CCDelayTime::create(1.15f),
                CCFadeTo::create(.42f,0),
                CCCallFunc::create(this, callfunc_selector(JideMenuLayer::finishIntro)), nullptr));
            Mod::get()->setSavedValue("hello-shown", true);
        }
        return true;
    }

    void finishIntro() {
        if (m_fields->intro) {
            m_fields->intro->removeFromParentAndCleanup(true);
            m_fields->intro = nullptr;
        }
    }

    void onJide(CCObject*) {
        auto p = m_fields->panel;
        p->stopAllActions();
        p->setVisible(true);
        p->setOpacity(0);
        p->setScale(.92f);
        p->runAction(CCSpawn::create(CCFadeTo::create(.18f,255), CCScaleTo::create(.18f,1.f), nullptr));
    }

    void onSaveKey(CCObject*) {
        if (m_fields->keyInput) m_fields->key = m_fields->keyInput->getString();
        Mod::get()->setSavedValue("activation-key", m_fields->key);
        FLAlertLayer::create("Jide","Key saved on this device. Online key verification is not configured yet.","OK")->show();
    }

    void onCloseKey(CCObject*) {
        auto p = m_fields->panel;
        p->stopAllActions();
        p->setVisible(false);
    }
};
