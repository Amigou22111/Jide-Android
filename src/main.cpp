#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_set>
#include <functional>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>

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
    {"ANTARCTIC", "CRYSTALLINE", "Cold facets, ice-cut framing and polar highlights", {31, 76, 112}, {89, 160, 205}, {190, 239, 255}, 4},
    {"AQUAMARINE", "OCEANIC", "Layered sea-glass details and flowing light", {18, 83, 91}, {42, 163, 159}, {143, 244, 224}, 2},
    {"EMBER", "WARM / TEXTURED", "Dense accents, sparks and warm edge lighting", {91, 43, 29}, {187, 87, 47}, {255, 185, 105}, 1},
    {"MONOLITH", "ARCHITECTURAL", "Heavy framing, repeated panels and hard corners", {48, 53, 61}, {118, 128, 139}, {216, 225, 232}, 3},
    {"HALO", "CELESTIAL", "Circular motifs, halos and balanced spacing", {72, 49, 104}, {151, 110, 198}, {229, 203, 255}, 0},
    {"ANNIHILATED", "HIGH CONTRAST", "Fractured shards, hard cuts and aggressive framing", {64, 23, 45}, {168, 43, 91}, {255, 116, 165}, 6},
    {"NINE CIRCLES", "PULSE / NEON", "Repeated rings, pulse nodes and rhythmic lines", {37, 25, 88}, {106, 62, 191}, {218, 164, 255}, 7}
};
constexpr size_t STYLE_COUNT = sizeof(STYLES) / sizeof(STYLES[0]);
size_t g_style = 0;
bool g_ambience = true;
bool g_cameraEnabled = true;
bool g_waterEnabled = true;
size_t g_palette = 0;
int g_detailLevel = 1;

// Hand-authored composition blueprints. Each blueprint adds a different
// architectural rhythm around the selected silhouette.
struct DecoBlueprint { char const* name; char const* hint; };
constexpr DecoBlueprint BLUEPRINTS[] = {
    {"FRAME", "Double perimeter and corner locks"},
    {"CATHEDRAL", "Repeated pillars and crown arches"},
    {"REEF", "Organic clusters and branching nodes"},
    {"SPIRE", "Tall rhythm towers and cross braces"},
    {"FRACTURE", "Alternating shards and broken rails"},
    {"HALO ARRAY", "Orbit nodes and concentric accents"}
};
constexpr size_t BLUEPRINT_COUNT = sizeof(BLUEPRINTS) / sizeof(BLUEPRINTS[0]);
size_t g_blueprint = 0;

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
    std::string extra;
};
void push(std::vector<Deco>& out, int id, float x, float y, float rot=0.f, float sx=1.f, float sy=1.f, int z=0, std::string extra="") {
    out.push_back({id,x,y,rot,sx,sy,z,extra});
}
std::string serialize(std::vector<Deco> const& items) {
    std::string s;
    for (auto const& d : items) {
        int editorLayer = d.z >= 6 ? 4 : (d.z >= 5 ? 3 : (d.z >= 3 ? 2 : 1));
        s += fmt::format("1,{},2,{},3,{},6,{},20,{},24,{},128,{},129,{}{};",
            d.id, num(d.x), num(d.y), num(d.rot), editorLayer, d.z, num(d.sx), num(d.sy), d.extra);
    }
    return s;
}

// Each family has a different construction grammar; this is geometry placement,
// not a palette-only tint operation.

std::vector<Deco> buildDecoration(CCArray* selected, JideStyle const& st) {
    std::vector<Deco> out;
    if (!selected || selected->count() == 0) return out;

    struct Cell { GameObject* object; float x; float y; int gx; int gy; };
    std::vector<Cell> cells;
    float minX=1e9f,minY=1e9f,maxX=-1e9f,maxY=-1e9f;
    std::unordered_set<unsigned long long> occupied;
    auto key=[](int x,int y)->unsigned long long {
        return (static_cast<unsigned long long>(static_cast<unsigned int>(x))<<32) |
            static_cast<unsigned int>(y);
    };
    for (auto raw : CCArrayExt<GameObject*>(selected)) {
        if (!raw || raw->m_isTrigger) continue;
        auto p=raw->getPosition();
        auto r=raw->getObjectRect();
        float l=r.size.width>0.f?r.origin.x:p.x-15.f;
        float b=r.size.height>0.f?r.origin.y:p.y-15.f;
        float rr=r.size.width>0.f?r.origin.x+r.size.width:p.x+15.f;
        float t=r.size.height>0.f?r.origin.y+r.size.height:p.y+15.f;
        minX=std::min(minX,l); minY=std::min(minY,b);
        maxX=std::max(maxX,rr); maxY=std::max(maxY,t);
        int gx=static_cast<int>(std::lround(p.x/30.f));
        int gy=static_cast<int>(std::lround(p.y/30.f));
        cells.push_back({raw,p.x,p.y,gx,gy});
        occupied.insert(key(gx,gy));
    }
    if(cells.empty()) return out;

    float width=std::max(30.f,maxX-minX);
    float height=std::max(30.f,maxY-minY);
    float cx=(minX+maxX)*.5f, cy=(minY+maxY)*.5f;
    float unit=30.f;
    float scale=std::clamp(std::min(width,height)/150.f,.55f,1.35f);
    auto has=[&](int x,int y){return occupied.find(key(x,y))!=occupied.end();};

    // Trace the real silhouette of the selection. Only exposed sides receive
    // trim, so stepped and EDL-created structures keep their actual shape.
    unsigned edgeBudget=520;
    for(auto const& c:cells) {
        if(edgeBudget<4) break;
        if(!has(c.gx,c.gy+1)) {
            push(out,468,c.x,c.y+unit*.5f,0.f,1.f,.72f,1); --edgeBudget;
        }
        if(!has(c.gx,c.gy-1)) {
            push(out,468,c.x,c.y-unit*.5f,180.f,1.f,.72f,1); --edgeBudget;
        }
        if(!has(c.gx+1,c.gy)) {
            push(out,471,c.x+unit*.5f,c.y,90.f,.72f,1.f,1); --edgeBudget;
        }
        if(!has(c.gx-1,c.gy)) {
            push(out,471,c.x-unit*.5f,c.y,270.f,.72f,1.f,1); --edgeBudget;
        }
    }

    // Structural anchors are placed at actual silhouette corners rather than
    // at four arbitrary corners of the bounding rectangle.
    std::vector<CCPoint> corners;
    for(auto const& c:cells) {
        int exposed=(has(c.gx,c.gy+1)?0:1)+(has(c.gx,c.gy-1)?0:1)+
            (has(c.gx+1,c.gy)?0:1)+(has(c.gx-1,c.gy)?0:1);
        if(exposed>=2) corners.push_back({c.x,c.y});
    }
    if(corners.size()>32) {
        std::vector<CCPoint> reduced;
        for(size_t i=0;i<corners.size();i+=std::max<size_t>(1,corners.size()/24))
            reduced.push_back(corners[i]);
        corners.swap(reduced);
    }

    int anchorId=st.motif==4?229:(st.motif==3?85:236);
    for(size_t i=0;i<corners.size();++i) {
        auto p=corners[i];
        push(out,anchorId,p.x,p.y,static_cast<float>((i%4)*90),.42f*scale,.42f*scale,3);
    }

    // Build a repeatable visual grammar for each preset. These are composed
    // from separate rails, nodes, shards, rings and support details; they are
    // not a recolor of one shared rectangle.
    int rhythm=std::clamp(static_cast<int>(width/72.f),2,18);
    switch(st.motif) {
        case 0: // COSMOS / HALO: orbital stations connected by fine rails.
            for(int i=0;i<rhythm;i++) {
                float x=minX+width*(i+.5f)/rhythm;
                float y=cy+std::sin(i*.82f)*std::min(16.f,height*.18f);
                push(out,236,x,y,0.f,.44f*scale,.44f*scale,3);
                push(out,1888,x+13.f*scale,y+10.f*scale,0.f,.24f*scale,.24f*scale,4);
                if(i) push(out,468,x- width/rhythm*.5f,y,0.f,
                    std::max(.45f,width/rhythm/30.f),.24f*scale,2);
            }
            push(out,405,cx,cy,0.f,.7f*scale,.7f*scale,3);
            break;
        case 1: // FRACTURE / EMBER: offset blades, sparks and broken diagonals.
        case 6:
            for(int i=0;i<rhythm;i++) {
                float x=minX+width*(i+.5f)/rhythm;
                float y=(i%2?maxY:minY)+(i%2?1.f:-1.f)*12.f*scale;
                push(out,(i%2)?18:19,x,y,(i%2)?155.f:25.f,.58f*scale,.78f*scale,3);
                push(out,20,x+((i%2)?-9.f:9.f)*scale,y+9.f*scale,0.f,.25f*scale,.25f*scale,4);
                if(i%2==0) push(out,1887,x,y+18.f*scale,0.f,.2f*scale,.2f*scale,5);
            }
            push(out,85,minX,cy,45.f,.6f*scale,.6f*scale,3);
            push(out,85,maxX,cy,135.f,.6f*scale,.6f*scale,3);
            break;
        case 2: // AURORA / AQUAMARINE: flowing wave ribbons and light nodes.
            for(int i=0;i<=rhythm*2;i++) {
                float t=static_cast<float>(i)/(rhythm*2);
                float x=minX+width*t;
                float y=cy+std::sin(t*6.28318f*1.35f)*std::min(height*.22f,24.f);
                push(out,(i%2)?1887:1888,x,y,0.f,(i%3==0?.34f:.22f)*scale,
                    (i%3==0?.34f:.22f)*scale,4);
                if(i%2==0) push(out,157,x,y-8.f*scale,0.f,.48f*scale,.28f*scale,2);
            }
            push(out,129,minX-8.f*scale,cy,0.f,.48f*scale,.48f*scale,3);
            push(out,130,maxX+8.f*scale,cy,0.f,.48f*scale,.48f*scale,3);
            break;
        case 3: // CIRCUIT / MONOLITH: bus rails, evenly spaced ports and braces.
            for(int row=-1;row<=1;row+=2) {
                float y=cy+row*std::min(height*.28f,24.f);
                push(out,468,minX,y,0.f,std::max(.8f,width/30.f),.38f*scale,2);
                for(int i=0;i<=rhythm;i++) {
                    float x=minX+width*i/rhythm;
                    push(out,50,x,y,0.f,.3f*scale,.3f*scale,4);
                    if(i%2==0) push(out,238,x,y-row*7.f*scale,90.f,.34f*scale,.34f*scale,3);
                }
            }
            push(out,237,cx,maxY+12.f*scale,0.f,std::max(.8f,width/90.f),.55f*scale,3);
            push(out,87,cx,minY-12.f*scale,0.f,.62f*scale,.62f*scale,3);
            break;
        case 4: // ANTARCTIC: crystal clusters and layered ice facets.
            for(int i=0;i<rhythm;i++) {
                float x=minX+width*(i+.5f)/rhythm;
                float y=(i%2)?maxY+12.f*scale:minY-12.f*scale;
                push(out,229,x,y,(i%2)?0.f:180.f,.55f*scale,.8f*scale,3);
                push(out,177,x-8.f*scale,cy,90.f,.28f*scale,.48f*scale,3);
                push(out,178,x+8.f*scale,cy,270.f,.28f*scale,.48f*scale,3);
                push(out,1888,x,y+(i%2?8.f:-8.f)*scale,0.f,.2f*scale,.2f*scale,5);
            }
            push(out,231,cx,maxY+18.f*scale,0.f,.75f*scale,.75f*scale,4);
            break;
        case 7: // NINE CIRCLES: layered ring sequence with a continuous pulse line.
            for(int i=0;i<9;i++) {
                float t=(i+.5f)/9.f;
                float x=minX+width*t;
                float y=cy+((i%2)?1.f:-1.f)*std::min(height*.2f,20.f);
                float s=(i%3==0?.68f:.43f)*scale;
                push(out,236,x,y,0.f,s,s,3);
                push(out,50,x,y,0.f,.22f*scale,.22f*scale,4);
                push(out,1887,x,cy,0.f,.2f*scale,.2f*scale,5);
            }
            push(out,468,cx,cy,0.f,std::max(.8f,width/30.f),.18f*scale,2);
            break;
        default: // VOIDLINE and clean styles: broken rails and sparse pin lights.
            for(int i=0;i<rhythm;i++) {
                float x=minX+width*(i+.5f)/rhythm;
                if(i%2==0) push(out,468,x,maxY+9.f*scale,0.f,
                    std::max(.55f,width/rhythm/30.f),.32f*scale,2);
                push(out,50,x,cy,0.f,.24f*scale,.24f*scale,4);
            }
            push(out,467,cx,cy,0.f,std::max(.8f,width/30.f),std::max(.8f,height/30.f),0);
            break;
    }


    // Blueprint grammar is attached to the real selected silhouette.
    // Avoid drawing a second rectangle around the selection: every module
    // anchors to exposed cells and actual contour corners.
    auto exposedSides=[&](Cell const& cell) {
        return std::array<bool,4>{
            !has(cell.gx,cell.gy+1), !has(cell.gx+1,cell.gy),
            !has(cell.gx,cell.gy-1), !has(cell.gx-1,cell.gy)
        };
    };
    int contourStride=std::max(1,static_cast<int>(cells.size()/
        (g_detailLevel==0?12:(g_detailLevel==1?26:44))));
    switch(g_blueprint) {
        case 0: { // FRAME: layered trim only on exposed contour edges.
            for(size_t i=0;i<cells.size();i+=contourStride) {
                auto const& cell=cells[i]; auto sides=exposedSides(cell);
                if(sides[0]) push(out,468,cell.x,cell.y+15.f,0.f,.72f*scale,.22f*scale,2);
                if(sides[1]) push(out,471,cell.x+15.f,cell.y,90.f,.22f*scale,.72f*scale,2);
                if(sides[2]) push(out,468,cell.x,cell.y-15.f,180.f,.72f*scale,.22f*scale,2);
                if(sides[3]) push(out,471,cell.x-15.f,cell.y,270.f,.22f*scale,.72f*scale,2);
            }
            for(size_t i=0;i<corners.size();i+=std::max<size_t>(1,corners.size()/16))
                push(out,236,corners[i].x,corners[i].y,0.f,.48f*scale,.48f*scale,4);
            break;
        }
        case 1: { // CATHEDRAL: repeated buttresses grow from contour corners.
            for(size_t i=0;i<corners.size();i+=std::max<size_t>(1,corners.size()/12)) {
                auto p=corners[i];
                float dir=p.x<cx?-1.f:1.f, vert=p.y<cy?-1.f:1.f;
                push(out,468,p.x+dir*7.f*scale,p.y,90.f,.3f*scale,.9f*scale,2);
                push(out,85,p.x+dir*9.f*scale,p.y+vert*9.f*scale,45.f,.42f*scale,.42f*scale,4);
                push(out,50,p.x,p.y,0.f,.22f*scale,.22f*scale,5);
            }
            break;
        }
        case 2: { // REEF: branching growth on alternating exposed cells.
            for(size_t i=0;i<cells.size();i+=contourStride) {
                auto const& cell=cells[i]; auto sides=exposedSides(cell);
                int side=static_cast<int>((i/contourStride)%4);
                if(!sides[side]) {
                    for(int k=0;k<4;k++) if(sides[k]) { side=k; break; }
                }
                static constexpr float dx[]={0.f,1.f,0.f,-1.f};
                static constexpr float dy[]={1.f,0.f,-1.f,0.f};
                float x=cell.x+dx[side]*19.f*scale, y=cell.y+dy[side]*19.f*scale;
                push(out,468,x,y,(side%2)?90.f:0.f,.2f*scale,.62f*scale,3);
                push(out,1888,x+dx[side]*8.f*scale,y+dy[side]*8.f*scale,0.f,.28f*scale,.28f*scale,5);
            }
            break;
        }
        case 3: { // SPIRE: vertical accents at real topmost contour cells.
            for(size_t i=0;i<cells.size();i+=contourStride) {
                auto const& cell=cells[i];
                if(cell.y < cy || has(cell.gx,cell.gy+1)) continue;
                float h=std::clamp(height*.18f,18.f,54.f)*scale;
                push(out,468,cell.x,cell.y+h*.5f,90.f,.24f*scale,h/30.f,2);
                push(out,236,cell.x,cell.y+h,0.f,.42f*scale,.42f*scale,4);
            }
            break;
        }
        case 4: { // FRACTURE: alternating diagonal plates at contour corners.
            for(size_t i=0;i<corners.size();i+=std::max<size_t>(1,corners.size()/18)) {
                auto p=corners[i];
                float angle=((i/2)%2)?-35.f:35.f;
                push(out,85,p.x,p.y,angle,.62f*scale,.38f*scale,4);
                push(out,1887,p.x+std::cos(angle*.0174533f)*9.f*scale,
                    p.y+std::sin(angle*.0174533f)*9.f*scale,0.f,.2f*scale,.2f*scale,5);
            }
            break;
        }
        default: { // HALO ARRAY: small orbit clusters around contour anchors.
            for(size_t i=0;i<corners.size();i+=std::max<size_t>(1,corners.size()/14)) {
                auto p=corners[i];
                float radius=8.f*scale;
                for(int n=0;n<3;n++) {
                    float a=(i*.47f+n*2.0944f);
                    push(out,1888,p.x+std::cos(a)*radius,p.y+std::sin(a)*radius,
                        0.f,.24f*scale,.24f*scale,5);
                }
                push(out,236,p.x,p.y,0.f,.38f*scale,.38f*scale,4);
            }
            break;
        }
    }

    // Add small insets at selected structural cells. Their spacing is
    // deterministic, so repeated preview/apply operations produce the same layout.
    int stride=std::max(1,static_cast<int>(cells.size()/(g_detailLevel==0?10:(g_detailLevel==1?24:42))));
    for(size_t i=0;i<cells.size();i+=stride) {
        auto const& c=cells[i];
        int pattern=static_cast<int>((i*7+static_cast<size_t>(st.motif)*3)%4);
        if(pattern==0) push(out,50,c.x,c.y,.0f,.22f*scale,.22f*scale,4);
        else if(pattern==1) push(out,51,c.x,c.y,45.f,.2f*scale,.2f*scale,4);
        else if(pattern==2) push(out,1887,c.x+7.f*scale,c.y+7.f*scale,0.f,.18f*scale,.18f*scale,5);
    }

    if(g_ambience) {
        int particles=g_detailLevel==0?0:std::clamp(static_cast<int>(width/(g_detailLevel==1?58.f:34.f)),4,28);
        for(int i=0;i<particles;i++) {
            float t=(i+.5f)/particles;
            float x=minX+width*t;
            float y=cy+std::sin(t*9.42f+st.motif)*std::min(height*.32f,28.f);
            push(out,(i%2)?1887:1888,x,y,0.f,.2f*scale,.2f*scale,5);
        }
    }

    // Camera and shader triggers are deliberately excluded from decor preview.
    // They require dedicated, version-verified trigger serialization; injecting
    // raw trigger fields into a bulk paste can crash the editor on some GD builds.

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

class JideToggleDragDelegate : public CCObject, public CCTargetedTouchDelegate {
public:
    std::function<bool(CCTouch*, CCEvent*)> began;
    std::function<void(CCTouch*, CCEvent*)> moved;
    std::function<void(CCTouch*, CCEvent*)> ended;
    std::function<void(CCTouch*, CCEvent*)> cancelled;

    static JideToggleDragDelegate* create() {
        auto ret = new JideToggleDragDelegate();
        if (ret) { ret->autorelease(); return ret; }
        return nullptr;
    }
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        return began ? began(touch, event) : false;
    }
    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (moved) moved(touch, event);
    }
    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (ended) ended(touch, event);
    }
    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        if (cancelled) cancelled(touch, event);
    }
};

class $modify(JideEditorUI, EditorUI) {
    struct Fields {
        float panelScale = 1.f;

        CCLayerColor* panel = nullptr;
        CCMenu* controls = nullptr;
        CCMenu* decorOptions = nullptr;
        CCMenu* cameraOptions = nullptr;
        CCMenu* effectsOptions = nullptr;
        CCMenu* tabMenu = nullptr;
        int activeTab = 0;
        CCArray* previewObjects = nullptr;
        CCArray* sourceSelection = nullptr;
        CCMenuItemSpriteExtra* previewButton = nullptr;
        CCMenuItemSpriteExtra* cancelButton = nullptr;
        CCMenuItemSpriteExtra* confirmButton = nullptr;
        CCMenu* toggleMenu = nullptr;
        JideToggleDragDelegate* dragListener = nullptr;
        bool draggingToggle = false;
        bool movedToggle = false;
        CCPoint toggleTouchOffset = {0,0};
        CCPoint toggleTouchStart = {0,0};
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
        // Compact circular launcher with a clear rim, inset ring and custom J mark.
        // Keep explicit bounds so the drag delegate has a reliable 56px hit target.
        circle->setContentSize({56.f, 56.f});
        circle->drawDot({28,28},27.5f,{.025f,.72f,.66f,.22f});
        circle->drawDot({28,28},25.f,{.20f,.88f,.78f,1.f});
        circle->drawDot({28,28},22.5f,{.025f,.055f,.085f,1.f});
        circle->drawDot({28,28},19.5f,{.045f,.105f,.135f,1.f});
        circle->drawCircle({28,28},16.5f,{.10f,.25f,.28f,.95f},1.0f,{.02f,.08f,.09f,.95f},24);
        circle->drawSegment({17,39},{23,43},1.2f,{.62f,.98f,.92f,.65f});
        auto glyph = label("J", 1.02f, {232,255,251});
        if (glyph) { glyph->setPosition({28,27}); circle->addChild(glyph,2); }
        auto item = CCMenuItemSpriteExtra::create(circle,this,menu_selector(JideEditorUI::onToggle));
        item->setID("jide-toggle"_spr);
        item->setPosition({28.f,28.f});
        toggle->addChild(item);
        toggle->setContentSize({56.f,56.f});
        toggle->setAnchorPoint({0.f,0.f});
        float defaultToggleX = win.width - 70.f;
        float defaultToggleY = win.height * .52f - 28.f;
        float savedToggleX = Mod::get()->getSavedValue<float>("toggle-x", defaultToggleX);
        float savedToggleY = Mod::get()->getSavedValue<float>("toggle-y", defaultToggleY);
        savedToggleX = std::clamp(savedToggleX, 0.f, win.width - 56.f);
        savedToggleY = std::clamp(savedToggleY, 0.f, win.height - 56.f);
        toggle->setPosition({savedToggleX, savedToggleY});
        addChild(toggle,1200);
        m_fields->toggleMenu = toggle;

        // A short tap opens the studio; dragging repositions the floating J
        // button and stores its location for the next editor session.
        auto dragListener = JideToggleDragDelegate::create();
        dragListener->began = [this](CCTouch* touch, CCEvent*) {
            if (!m_fields->toggleMenu || !m_fields->toggleMenu->isVisible()) return false;
            auto local = m_fields->toggleMenu->convertToNodeSpace(touch->getLocation());
            if (!CCRect(0,0,56,56).containsPoint(local)) return false;
            auto inParent = this->convertToNodeSpace(touch->getLocation());
            m_fields->draggingToggle = true;
            m_fields->movedToggle = false;
            m_fields->toggleTouchStart = inParent;
            m_fields->toggleTouchOffset = ccpSub(m_fields->toggleMenu->getPosition(), inParent);
            return true;
        };
        dragListener->moved = [this, win](CCTouch* touch, CCEvent*) {
            if (!m_fields->draggingToggle || !m_fields->toggleMenu) return;
            auto inParent = this->convertToNodeSpace(touch->getLocation());
            if (ccpDistance(inParent, m_fields->toggleTouchStart) > 7.f) m_fields->movedToggle = true;
            auto pos = ccpAdd(inParent, m_fields->toggleTouchOffset);
            pos.x = std::clamp(pos.x, 0.f, win.width - 56.f);
            pos.y = std::clamp(pos.y, 0.f, win.height - 56.f);
            m_fields->toggleMenu->setPosition(pos);
        };
        dragListener->ended = [this](CCTouch*, CCEvent*) {
            if (!m_fields->draggingToggle) return;
            m_fields->draggingToggle = false;
            auto pos = m_fields->toggleMenu->getPosition();
            Mod::get()->setSavedValue("toggle-x", pos.x);
            Mod::get()->setSavedValue("toggle-y", pos.y);
            if (!m_fields->movedToggle) onToggle(nullptr);
        };
        dragListener->cancelled = [this](CCTouch*, CCEvent*) {
            m_fields->draggingToggle = false;
        };
        m_fields->dragListener = dragListener;
        CCTouchDispatcher::get()->addTargetedDelegate(dragListener, -500, true);

        // Responsive studio canvas: centered, with distinct navigation,
        // style selection, live preview, settings and action areas.
        constexpr float W=460.f, H=420.f;
        auto panel=CCLayerColor::create({7,12,22,252},W,H);
        panel->setContentSize({W,H});
        float uiScale = std::min({1.f, (win.width-18.f)/W, (win.height-18.f)/H});
        panel->setScale(uiScale);
        panel->setCascadeOpacityEnabled(true);
        m_fields->panelScale = uiScale;
        panel->setPosition({(win.width-W*uiScale)*.5f,(win.height-H*uiScale)*.5f});
        panel->setID("jide-studio-panel"_spr);
        addChild(panel,1190);
        m_fields->panel=panel;

        auto top=CCLayerColor::create({64,224,202,255},W,3.f);
        top->setPosition({0,H-3.f}); panel->addChild(top);
        auto header=CCLayerColor::create({12,22,34,255},W,H-3.f);
        header->setPosition({0,3.f}); panel->addChild(header);
        // Subtle technical texture drawn natively: no external font/image dependency.
        auto panelDetail=CCDrawNode::create();
        panelDetail->setContentSize({W,H});
        for (int x=116; x<W-12; x+=24)
            panelDetail->drawSegment({static_cast<float>(x),66.f},{static_cast<float>(x),H-66.f},.45f,{.16f,.34f,.39f,.16f});
        for (int y=84; y<H-70; y+=24)
            panelDetail->drawSegment({116.f,static_cast<float>(y)},{W-12.f,static_cast<float>(y)},.45f,{.16f,.34f,.39f,.12f});
        panelDetail->drawSegment({116.f,H-68.f},{W-12.f,H-68.f},1.f,{.25f,.75f,.68f,.42f});
        panel->addChild(panelDetail,2);
        auto headerLine=CCLayerColor::create({25,61,72,255},W,1.f);
        headerLine->setPosition({0,H-58.f}); panel->addChild(headerLine);
        addText(panel,"JIDE",20,H-29.f,.68f,{242,250,255});
        addText(panel,"DECORATION WORKSPACE",94,H-27.f,.29f,{105,224,205});
        addText(panel,"BUILD A STYLE  /  PREVIEW IT  /  KEEP OR DISCARD",20,H-48.f,.205f,{135,157,174});

        // Style browser card
        auto rail=CCLayerColor::create({10,19,30,255},94.f,316.f);
        rail->setPosition({12,72}); panel->addChild(rail);
        auto railLine=CCLayerColor::create({35,76,86,255},1.f,284.f);
        railLine->setPosition({106,88}); panel->addChild(railLine);
        addText(panel,"WORKSPACE",22,365,.20f,{104,224,205});
        auto styleCard=CCLayerColor::create({15,28,42,255},326.f,92.f);
        styleCard->setPosition({120,292}); panel->addChild(styleCard);
        auto styleAccent=CCLayerColor::create({55,213,193,255},3.f,66.f);
        styleAccent->setPosition({120,305}); panel->addChild(styleAccent);
        m_fields->styleName=label(STYLES[g_style].name,.72f,{245,250,255});
        if(m_fields->styleName){m_fields->styleName->setAnchorPoint({0,.5f});m_fields->styleName->setPosition({136,342});panel->addChild(m_fields->styleName);}
        m_fields->family=label(STYLES[g_style].family,.25f,{105,224,205});
        if(m_fields->family){m_fields->family->setAnchorPoint({0,.5f});m_fields->family->setPosition({136,321});panel->addChild(m_fields->family);}
        m_fields->description=label(STYLES[g_style].description,.235f,{183,198,211});
        if(m_fields->description){m_fields->description->setAnchorPoint({0,.5f});m_fields->description->setPosition({136,301});panel->addChild(m_fields->description);}

        auto previewTitle=label("STYLE SAMPLE",.20f,{105,224,205});
        if(previewTitle){previewTitle->setAnchorPoint({0,.5f});previewTitle->setPosition({130,276});panel->addChild(previewTitle);}
        auto preview=CCDrawNode::create();
        preview->setContentSize({316.f,70.f});
        preview->setPosition({126,196});
        panel->addChild(preview);
        m_fields->preview=preview;
        refresh();

        auto menu=CCMenu::create();
        auto prev=CCMenuItemSpriteExtra::create(label("<",.72f,{210,235,239}),this,menu_selector(JideEditorUI::onPrev));
        auto next=CCMenuItemSpriteExtra::create(label(">",.72f,{210,235,239}),this,menu_selector(JideEditorUI::onNext));
        prev->setPosition({407.f,350.f});
        next->setPosition({436.f,350.f});
        auto previewButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("GENERATE PREVIEW",170,0,.54f,true,"goldFont.fnt","GJ_button_01.png",26.f),
            this,menu_selector(JideEditorUI::onPreview));
        auto cancelButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("DISCARD",112,0,.52f,true,"goldFont.fnt","GJ_button_06.png",26.f),
            this,menu_selector(JideEditorUI::onCancelPreview));
        auto confirmButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("APPLY DECOR",126,0,.52f,true,"goldFont.fnt","GJ_button_01.png",26.f),
            this,menu_selector(JideEditorUI::onConfirmPreview));
        previewButton->setPosition({W*.5f+44.f,28.f});
        cancelButton->setPosition({W*.5f-72.f,28.f});
        confirmButton->setPosition({W*.5f+72.f,28.f});
        menu->addChild(prev); menu->addChild(next);
        menu->addChild(previewButton); menu->addChild(cancelButton); menu->addChild(confirmButton);
        menu->setContentSize({W,H}); menu->setAnchorPoint({0.f,0.f}); menu->setPosition({0.f,0.f});
        panel->addChild(menu,30);
        m_fields->controls=menu;
        m_fields->previewButton=previewButton;
        m_fields->cancelButton=cancelButton;
        m_fields->confirmButton=confirmButton;
        cancelButton->setVisible(false); confirmButton->setVisible(false);

        // Navigation is separated from settings; every page has a clear title
        // and a short explanation of what its switches actually add.
        auto decorOptions=CCMenu::create();
        auto cameraOptions=CCMenu::create();
        auto effectsOptions=CCMenu::create();
        auto decorTitle=label("DECOR SETTINGS",.20f,{135,162,181});
        if(decorTitle){decorTitle->setAnchorPoint({0,.5f});decorTitle->setPosition({130,177});decorOptions->addChild(decorTitle);}
        auto ambienceButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_ambience?"AMBIENCE  ON":"AMBIENCE  OFF",132,0,.47f,true,"goldFont.fnt",g_ambience?"GJ_button_01.png":"GJ_button_05.png",24.f),
            this,menu_selector(JideEditorUI::onToggleAmbience));
        auto paletteButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("COLOR PALETTE",132,0,.47f,true,"goldFont.fnt","GJ_button_01.png",22.f),
            this,menu_selector(JideEditorUI::onNextPalette));
        auto detailButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("DENSITY: MED",112,0,.44f,true,"goldFont.fnt","GJ_button_01.png",20.f),
            this,menu_selector(JideEditorUI::onDetailLevel));
        auto blueprintButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create("FORM: FRAME",112,0,.44f,true,"goldFont.fnt","GJ_button_01.png",20.f),
            this,menu_selector(JideEditorUI::onNextBlueprint));
        ambienceButton->setPosition({W*.5f-92.f,145.f});
        paletteButton->setPosition({W*.5f+70.f,145.f});
        detailButton->setPosition({W*.5f-92.f,108.f});
        blueprintButton->setPosition({W*.5f+70.f,108.f});
        decorOptions->addChild(ambienceButton); decorOptions->addChild(paletteButton);
        decorOptions->addChild(detailButton); decorOptions->addChild(blueprintButton);

        auto cameraTitle=label("CAMERA SETTINGS",.21f,{135,162,181});
        auto cameraHint=label("Camera cues are separate from decoration preview.",.19f,{183,198,211});
        if(cameraTitle){cameraTitle->setAnchorPoint({0,.5f});cameraTitle->setPosition({132,174});cameraOptions->addChild(cameraTitle);}
        if(cameraHint){cameraHint->setAnchorPoint({0,.5f});cameraHint->setPosition({132,151});cameraOptions->addChild(cameraHint);}
        auto cameraButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_cameraEnabled?"CAMERA CUES  ON":"CAMERA CUES  OFF",190,0,.54f,true,"goldFont.fnt",g_cameraEnabled?"GJ_button_01.png":"GJ_button_05.png",24.f),
            this,menu_selector(JideEditorUI::onToggleCamera));
        cameraButton->setPosition({W*.5f+42.f,112.f}); cameraOptions->addChild(cameraButton);

        auto effectsTitle=label("SCENE EFFECTS",.21f,{135,162,181});
        auto effectsHint=label("Water theme toggle. Full-screen post FX are not included.",.18f,{183,198,211});
        if(effectsTitle){effectsTitle->setAnchorPoint({0,.5f});effectsTitle->setPosition({132,174});effectsOptions->addChild(effectsTitle);}
        if(effectsHint){effectsHint->setAnchorPoint({0,.5f});effectsHint->setPosition({132,151});effectsOptions->addChild(effectsHint);}
        auto waterButton=CCMenuItemSpriteExtra::create(
            ButtonSprite::create(g_waterEnabled?"WATER THEME  ON":"WATER THEME  OFF",178,0,.50f,true,"goldFont.fnt",g_waterEnabled?"GJ_button_01.png":"GJ_button_05.png",24.f),
            this,menu_selector(JideEditorUI::onToggleWater));
        waterButton->setPosition({W*.5f+42.f,112.f}); effectsOptions->addChild(waterButton);

        for(auto options:{decorOptions,cameraOptions,effectsOptions}){
            options->setContentSize({W,H}); options->setAnchorPoint({0.f,0.f});
            options->setPosition({0.f,0.f}); panel->addChild(options,21);
        }
        m_fields->decorOptions=decorOptions;
        m_fields->cameraOptions=cameraOptions;
        m_fields->effectsOptions=effectsOptions;

        auto tabs=CCMenu::create();
        const char* tabNames[]={"DECOR","CAMERA","EFFECTS"};
        SEL_MenuHandler tabCallbacks[]={menu_selector(JideEditorUI::onTabDecor),menu_selector(JideEditorUI::onTabCamera),menu_selector(JideEditorUI::onTabEffects)};
        float tabX[]={59.f,59.f,59.f};
        float tabY[]={300.f,246.f,192.f};
        for(int i=0;i<3;i++){
            auto tab=CCMenuItemSpriteExtra::create(
                ButtonSprite::create(tabNames[i],78,0,.43f,true,"goldFont.fnt",i==0?"GJ_button_01.png":"GJ_button_05.png",24.f),
                this,tabCallbacks[i]);
            tab->setPosition({tabX[i],tabY[i]}); tabs->addChild(tab);
        }
        tabs->setContentSize({W,H}); tabs->setAnchorPoint({0.f,0.f}); tabs->setPosition({0.f,0.f});
        panel->addChild(tabs,22);
        m_fields->tabMenu=tabs;
        m_fields->decorOptions->setVisible(true);
        m_fields->cameraOptions->setVisible(false);
        m_fields->effectsOptions->setVisible(false);
        m_fields->activeTab=0;

        auto footer=CCLayerColor::create({11,20,31,255},W,60.f);
        footer->setPosition({0,0}); panel->addChild(footer,25);
        auto footerLine=CCLayerColor::create({31,69,80,255},W,1.f);
        footerLine->setPosition({0,59}); panel->addChild(footerLine,26);
        addText(panel,"PREVIEW IS TEMPORARY UNTIL APPLY",16,75,.18f,{130,157,173});
        auto closeMenu=CCMenu::create();
        auto close=CCMenuItemSpriteExtra::create(ButtonSprite::create("CLOSE",72,0,.40f,true,"goldFont.fnt","GJ_button_05.png",20.f),this,menu_selector(JideEditorUI::onToggle));
        close->setPosition({W-49.f,H-29.f}); closeMenu->addChild(close);
        closeMenu->setContentSize({W,H}); closeMenu->setPosition({0,0}); panel->addChild(closeMenu,31);

        panel->setVisible(false); menu->setVisible(false);
        return true;
    }


    void onExit() override {
        if (m_fields->dragListener) {
            CCTouchDispatcher::get()->removeDelegate(m_fields->dragListener);
            m_fields->dragListener = nullptr;
        }
        EditorUI::onExit();
    }

    void refresh() {
        auto const& s=STYLES[g_style];
        if(m_fields->styleName)m_fields->styleName->setString(s.name);
        if(m_fields->family)m_fields->family->setString(s.family);
        if(m_fields->description)m_fields->description->setString(s.description);
        auto d=m_fields->preview;
        if(!d) return;
        d->clear();
        d->drawRect(CCRect(0,0,380,66),{.025f,.045f,.070f,.98f},1.f,{.13f,.24f,.30f,.9f});
        auto color=[](ccColor3B c){return ccc4f(c.r/255.f,c.g/255.f,c.b/255.f,1.f);};
        static ccColor3B palettes[4][3] = {
            {{34,39,93},{91,104,196},{164,184,255}},
            {{18,83,91},{42,163,159},{143,244,224}},
            {{91,43,29},{187,87,47},{255,185,105}},
            {{48,53,61},{118,128,139},{216,225,232}}
        };
        auto a=color(palettes[g_palette][0]), b=color(palettes[g_palette][1]), hi=color(palettes[g_palette][2]);
        d->drawSegment({18,13},{362,13},1.6f,b);
        d->drawSegment({18,53},{362,53},1.6f,b);
        d->drawSegment({18,13},{18,53},1.6f,b);
        d->drawSegment({362,13},{362,53},1.6f,b);
        d->drawDot({18,13},3.5f,hi); d->drawDot({362,13},3.5f,hi);
        d->drawDot({18,53},3.5f,hi); d->drawDot({362,53},3.5f,hi);
        d->drawSegment({42,33},{338,33},1.f,a);
        if(s.motif==0) {
            for(int i=0;i<8;i++){float t=i*0.785398f; CCPoint p1={190+13*std::cos(t),33+13*std::sin(t)}; CCPoint p2={190+19*std::cos(t+.35f),33+19*std::sin(t+.35f)}; d->drawSegment(p1,p2,2.f,hi);}
            d->drawDot({190,33},5.f,b); d->drawDot({120,33},3.f,hi); d->drawDot({260,33},3.f,hi);
        } else if(s.motif==1) {
            CCPoint p[4]={{168,19},{182,47},{198,19},{212,47}};
            d->drawSegment(p[0],p[1],2.2f,hi); d->drawSegment(p[1],p[2],2.2f,hi); d->drawSegment(p[2],p[3],2.2f,hi);
            d->drawDot({88,33},3.f,b); d->drawDot({292,33},3.f,b);
        } else if(s.motif==2) {
            for(int i=0;i<9;i++){float x=94+i*24.f; float y=33+8*std::sin(i*.8f); if(i) {float px=94+(i-1)*24.f; float py=33+8*std::sin((i-1)*.8f); d->drawSegment({px,py},{x,y},2.f,hi);}}
            d->drawDot({80,33},4.f,b); d->drawDot({300,33},4.f,b);
        } else if(s.motif==3) {
            for(int i=0;i<5;i++){float x=100+i*45.f; d->drawSegment({x,20},{x,46},1.5f,b); d->drawDot({x,33},3.2f,hi);}
            d->drawSegment({100,20},{280,20},1.4f,hi); d->drawSegment({100,46},{280,46},1.4f,hi);
        } else if(s.motif==4) {
            CCPoint p[4]={{190,51},{208,33},{190,15},{172,33}};
            d->drawPolygon(p,4,hi,.8f,b);
            d->drawSegment({108,20},{122,46},1.8f,hi); d->drawSegment({272,20},{258,46},1.8f,hi);
            d->drawDot({190,33},3.f,a);
        } else if(s.motif==6) {
            for(int i=0;i<5;i++){float x=90+i*50.f; float y=(i%2)?46.f:20.f; d->drawSegment({x-10,y-9},{x+10,31},2.f,hi); d->drawSegment({x+10,31},{x+18,y+8},1.6f,b);}
            d->drawSegment({70,17},{310,49},.8f,b); d->drawSegment({70,49},{310,17},.8f,b);
        } else if(s.motif==7) {
            for(int i=0;i<9;i++){float x=82+i*37.f; d->drawDot({x,31},(i%3==0)?7.f:5.f,b); d->drawDot({x,31},2.4f,hi);}
            d->drawSegment({42,33},{338,33},.9f,hi);
        } else {
            d->drawSegment({80,20},{300,20},1.f,hi);
            d->drawSegment({80,46},{300,46},1.f,hi);
            d->drawDot({190,33},4.f,hi);
        }
    }

    void setPanelOpen(bool show) {
        auto panel = m_fields->panel;
        if (!panel) return;
        m_fields->controls->setVisible(show);
        panel->stopAllActions();
        if (show) {
            panel->setVisible(true);
            panel->setScale(m_fields->panelScale * .92f);
            panel->setOpacity(0);
            panel->runAction(CCSpawn::create(
                CCEaseBackOut::create(CCScaleTo::create(.24f,m_fields->panelScale)),
                CCFadeTo::create(.19f,250),
                nullptr
            ));
        } else {
            panel->runAction(CCSequence::create(
                CCSpawn::create(
                    CCEaseBackIn::create(CCScaleTo::create(.16f,m_fields->panelScale*.92f)),
                    CCFadeTo::create(.14f,0),
                    nullptr
                ),
                CCCallFunc::create(this,callfunc_selector(JideEditorUI::finishPanelClose)),
                nullptr
            ));
        }
    }

    void finishPanelClose() {
        if (!m_fields->panel) return;
        m_fields->panel->setVisible(false);
        m_fields->panel->setOpacity(250);
        m_fields->panel->setScale(m_fields->panelScale);
    }

    void onToggle(CCObject*) {
        setPanelOpen(!m_fields->panel->isVisible());
    }

    void animateStyleChange() {
        refresh();
        if (m_fields->preview) {
            m_fields->preview->stopAllActions();
            m_fields->preview->setScale(.94f);
            m_fields->preview->runAction(CCEaseBackOut::create(CCScaleTo::create(.2f,1.f)));
        }
        if (m_fields->styleName) {
            m_fields->styleName->stopAllActions();
            m_fields->styleName->setOpacity(80);
            m_fields->styleName->runAction(CCFadeTo::create(.18f,255));
        }
    }
    void onPrev(CCObject*) {g_style=(g_style+STYLE_COUNT-1)%STYLE_COUNT;animateStyleChange();}
    void onNext(CCObject*) {g_style=(g_style+1)%STYLE_COUNT;animateStyleChange();}

    void setActiveTab(int tab) {
        m_fields->activeTab = std::clamp(tab,0,2);
        if(m_fields->decorOptions)m_fields->decorOptions->setVisible(m_fields->activeTab==0);
        if(m_fields->cameraOptions)m_fields->cameraOptions->setVisible(m_fields->activeTab==1);
        if(m_fields->effectsOptions)m_fields->effectsOptions->setVisible(m_fields->activeTab==2);
        if(m_fields->tabMenu) {
            auto children=m_fields->tabMenu->getChildren();
            if(children) {
                int i=0;
                for(auto child : CCArrayExt<CCNode*>(children)) {
                    if(auto item=typeinfo_cast<CCMenuItemSpriteExtra*>(child)) {
                        auto sprite=typeinfo_cast<ButtonSprite*>(item->getNormalImage());
                        if(sprite) sprite->setColor(i==m_fields->activeTab ? ccColor3B{120,245,222} : ccColor3B{220,230,238});
                    }
                    ++i;
                }
            }
        }
    }
    void onTabDecor(CCObject*) { setActiveTab(0); }
    void onTabCamera(CCObject*) { setActiveTab(1); }
    void onTabEffects(CCObject*) { setActiveTab(2); }

    void onToggleAmbience(CCObject* sender) {
        g_ambience = !g_ambience;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_ambience ? "AMBIENCE  ON" : "AMBIENCE  OFF",142,0,.52f,true,"goldFont.fnt",g_ambience ? "GJ_button_01.png" : "GJ_button_05.png",24.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onDetailLevel(CCObject* sender) {
        g_detailLevel=(g_detailLevel+1)%3;
        static char const* names[]={"DENSITY: LOW","DENSITY: MED","DENSITY: HIGH"};
        if(auto item=typeinfo_cast<CCMenuItemSpriteExtra*>(sender))
            item->setNormalImage(ButtonSprite::create(names[g_detailLevel],112,0,.44f,true,"goldFont.fnt","GJ_button_01.png",20.f));
        if(m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onNextBlueprint(CCObject* sender) {
        g_blueprint=(g_blueprint+1)%BLUEPRINT_COUNT;
        if(auto item=typeinfo_cast<CCMenuItemSpriteExtra*>(sender))
            item->setNormalImage(ButtonSprite::create(
                fmt::format("FORM: {}",BLUEPRINTS[g_blueprint].name).c_str(),112,0,.44f,true,
                "goldFont.fnt","GJ_button_01.png",20.f));
        Notification::create(fmt::format("{} — {}",BLUEPRINTS[g_blueprint].name,
            BLUEPRINTS[g_blueprint].hint),NotificationIcon::Info)->show();
        if(m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onNextPalette(CCObject* sender) {
        g_palette = (g_palette + 1) % 4;
        static char const* names[] = {"COLORS: BLUE","COLORS: AQUA","COLORS: EMBER","COLORS: STEEL"};
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(names[g_palette],132,0,.47f,true,"goldFont.fnt","GJ_button_01.png",22.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }
    void onToggleCamera(CCObject* sender) {
        g_cameraEnabled = !g_cameraEnabled;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_cameraEnabled ? "CAMERA CUES  ON" : "CAMERA CUES  OFF",190,0,.54f,true,"goldFont.fnt",g_cameraEnabled ? "GJ_button_01.png" : "GJ_button_05.png",24.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }
    void onToggleWater(CCObject* sender) {
        g_waterEnabled = !g_waterEnabled;
        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            item->setNormalImage(ButtonSprite::create(g_waterEnabled ? "WATER FX  ON" : "WATER FX  OFF",190,0,.54f,true,"goldFont.fnt",g_waterEnabled ? "GJ_button_01.png" : "GJ_button_05.png",24.f));
        }
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
    }

    void onPreview(CCObject*) {
        if (m_fields->previewObjects && m_fields->previewObjects->count()) onCancelPreview(nullptr);
        auto selected = getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Jide","Select the structure you want to decorate first.","OK")->show();
            return;
        }
        // Fields outlive this callback. CCArray::createWithArray returns an
        // autoreleased array, so retain it before storing it in the layer.
        CC_SAFE_RELEASE(m_fields->sourceSelection);
        m_fields->sourceSelection = CCArray::createWithArray(selected);
        CC_SAFE_RETAIN(m_fields->sourceSelection);
        auto editor = LevelEditorLayer::get();
        if (!editor) return;
        if (m_fields->sourceSelection->count() > 1200) {
            CC_SAFE_RELEASE(m_fields->sourceSelection);
            m_fields->sourceSelection = nullptr;
            FLAlertLayer::create("Jide","Selection is too large. Select a smaller section (up to 1200 objects).","OK")->show();
            return;
        }
        auto items = buildDecoration(m_fields->sourceSelection, STYLES[g_style]);
        if (items.empty()) {
            FLAlertLayer::create("Jide","No usable structure was found in the selection.","OK")->show();
            return;
        }
        auto before = editor->getAllObjects();
        std::unordered_set<GameObject*> beforeObjects;
        if (before) for (auto obj : CCArrayExt<GameObject*>(before)) if (obj) beforeObjects.insert(obj);
        if (items.size() > 180) items.resize(180);
        // Keep GD's normal object limit enabled during preview creation.
        auto created = editor->createObjectsFromString(serialize(items),true,false);
        if (!created || created->count() == 0) {
            // GD may return an empty array even when it created objects. Diff by
            // pointer identity, not array index: editor objects may be sorted by X.
            auto after = editor->getAllObjects();
            if (after) {
                created = CCArray::create();
                for (auto obj : CCArrayExt<GameObject*>(after))
                    if (obj && !beforeObjects.contains(obj)) created->addObject(obj);
            }
        }
        if (!created || created->count() == 0) {
            FLAlertLayer::create("Jide","GD could not create the preview objects.","OK")->show();
            return;
        }
        // Keep the preview array alive across frames; the factory returns an
        // autoreleased CCArray and the layer stores it for Cancel / Apply.
        CC_SAFE_RELEASE(m_fields->previewObjects);
        m_fields->previewObjects = CCArray::createWithArray(created);
        CC_SAFE_RETAIN(m_fields->previewObjects);
        auto const& st = STYLES[g_style];
        static ccColor3B palettes[4][3] = {
            {{34,39,93},{91,104,196},{164,184,255}},
            {{18,83,91},{42,163,159},{143,244,224}},
            {{91,43,29},{187,87,47},{255,185,105}},
            {{48,53,61},{118,128,139},{216,225,232}}
        };
        auto mainColor = palettes[g_palette][0];
        auto detailColor = palettes[g_palette][1];
        auto glowColor = palettes[g_palette][2];
        if (m_fields->previewObjects->count() == items.size()) {
            for (unsigned i=0; i<items.size(); ++i) {
                auto obj=static_cast<GameObject*>(m_fields->previewObjects->objectAtIndex(i));
                if (!obj || obj->m_isTrigger) continue;
                auto layer=items[i].z;
                auto base=layer<=2?mainColor:(layer<=4?detailColor:glowColor);
                auto glow=layer<=2?detailColor:glowColor;
                obj->setObjectColor(base);
                obj->setChildColor(glow);
                obj->setGlowColor(glow);
                obj->updateObjectEditorColor();
                obj->setOpacity(155);
            }
        } else {
            for (auto obj : CCArrayExt<GameObject*>(m_fields->previewObjects)) {
                if (!obj || obj->m_isTrigger) continue;
                obj->setObjectColor(mainColor);
                obj->setChildColor(detailColor);
                obj->setGlowColor(glowColor);
                obj->updateObjectEditorColor();
                obj->setOpacity(155);
            }
        }
        deselectAll();
        m_fields->previewButton->setVisible(false);
        m_fields->cancelButton->setVisible(true);
        m_fields->confirmButton->setVisible(true);
        Notification::create("Preview mode — Cancel to remove, Apply to keep",NotificationIcon::Info)->show();
    }

    void onCancelPreview(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (editor && m_fields->previewObjects) {
            for (auto obj : CCArrayExt<GameObject*>(m_fields->previewObjects)) {
                if (obj) editor->removeObject(obj, false);
            }
        }
        CC_SAFE_RELEASE(m_fields->previewObjects);
        m_fields->previewObjects = nullptr;
        if (m_fields->sourceSelection && m_fields->sourceSelection->count()) {
            deselectAll();
            selectObjects(m_fields->sourceSelection,true);
            updateButtons();
        }
        CC_SAFE_RELEASE(m_fields->sourceSelection);
        m_fields->sourceSelection = nullptr;
        if (m_fields->previewButton) m_fields->previewButton->setVisible(true);
        if (m_fields->cancelButton) m_fields->cancelButton->setVisible(false);
        if (m_fields->confirmButton) m_fields->confirmButton->setVisible(false);
    }

    void onConfirmPreview(CCObject*) {
        auto editor = LevelEditorLayer::get();
        if (!editor || !m_fields->previewObjects || !m_fields->previewObjects->count()) return;
        auto kept = CCArray::createWithArray(m_fields->previewObjects);
        editor->addToUndoList(UndoObject::createWithArray(kept,UndoCommand::Paste),false);
        deselectAll();
        selectObjects(kept,true);
        updateButtons();
        Notification::create(fmt::format("{}: applied {} decor pieces",STYLES[g_style].name,kept->count()),NotificationIcon::Success)->show();
        CC_SAFE_RELEASE(m_fields->previewObjects);
        m_fields->previewObjects = nullptr;
        CC_SAFE_RELEASE(m_fields->sourceSelection);
        m_fields->sourceSelection = nullptr;
        m_fields->previewButton->setVisible(true);
        m_fields->cancelButton->setVisible(false);
        m_fields->confirmButton->setVisible(false);
        setPanelOpen(false);
    }};


class $modify(JideHelloLayer, MenuLayer) {
    struct Fields {
        CCLayerColor* intro = nullptr;
        CCNode* helloContent = nullptr;
        CCLayerColor* guideContent = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        if (Mod::get()->getSavedValue<bool>("hello-shown", false)) return true;

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto intro = CCLayerColor::create({4,8,15,248},win.width,win.height);
        if (!intro) return true;
        intro->setOpacity(0);
        intro->setCascadeOpacityEnabled(true);
        this->addChild(intro,2000);
        m_fields->intro = intro;

        auto helloGroup = CCNode::create();
        helloGroup->setPosition({0,0});
        intro->addChild(helloGroup);
        m_fields->helloContent = helloGroup;

        auto gem = CCDrawNode::create();
        CCPoint gemPts[]={{0,27},{27,54},{54,27},{27,0}};
        gem->drawPolygon(gemPts,4,{.12f,.72f,.67f,1.f},2.f,{.62f,1.f,.94f,1.f});
        gem->setPosition({win.width*.5f-27.f,win.height*.57f});
        helloGroup->addChild(gem);
        gem->setScale(.7f);
        gem->runAction(CCSequence::create(CCDelayTime::create(.35f),
            CCScaleTo::create(.42f,1.08f),CCScaleTo::create(.28f,1.f),nullptr));

        auto hello=CCLabelBMFont::create("HELLO","bigFont.fnt");
        hello->setPosition({win.width*.5f,win.height*.43f});
        hello->setScale(.72f); hello->setColor({238,255,252});
        helloGroup->addChild(hello);
        auto brand=CCLabelBMFont::create("J I D E","bigFont.fnt");
        brand->setPosition({win.width*.5f,win.height*.36f});
        brand->setScale(.38f); brand->setColor({105,224,205});
        helloGroup->addChild(brand);

        auto guide=CCLayerColor::create({0,0,0,0},win.width,win.height);
        guide->setOpacity(0);
        guide->setCascadeOpacityEnabled(true);
        intro->addChild(guide);
        m_fields->guideContent=guide;
        auto title=CCLabelBMFont::create("QUICK START","bigFont.fnt");
        title->setPosition({win.width*.5f,win.height*.69f});
        title->setScale(.58f); title->setColor({231,250,247}); guide->addChild(title);
        const char* steps[]={
            "01  Open a level in the editor",
            "02  Select the blocks you want to decorate",
            "03  Tap the floating JIDE button",
            "04  Preview a style, then press APPLY"
        };
        for(int i=0;i<4;i++){
            auto line=CCLabelBMFont::create(steps[i],"bigFont.fnt");
            line->setAnchorPoint({.5f,.5f});
            line->setPosition({win.width*.5f,win.height*(.58f-i*.085f)});
            line->setScale(.31f); line->setColor({175,207,215});
            guide->addChild(line);
        }
        auto note=CCLabelBMFont::create("Use UNDO to revert a generated composition","bigFont.fnt");
        note->setPosition({win.width*.5f,win.height*.19f});
        note->setScale(.25f); note->setColor({105,224,205}); guide->addChild(note);

        intro->runAction(CCSequence::create(
            CCFadeTo::create(.32f,255),
            CCDelayTime::create(1.35f),
            CCFadeTo::create(.35f,0),
            CCCallFunc::create(this,callfunc_selector(JideHelloLayer::showGuide)),
            nullptr
        ));
        return true;
    }

    void showGuide() {
        if(!m_fields->intro || !m_fields->guideContent) return;
        m_fields->intro->setOpacity(255);
        m_fields->helloContent->setVisible(false);
        m_fields->guideContent->setOpacity(0);
        m_fields->guideContent->runAction(CCSequence::create(
            CCFadeTo::create(.3f,255),
            CCDelayTime::create(4.2f),
            CCFadeTo::create(.4f,0),
            CCCallFunc::create(this,callfunc_selector(JideHelloLayer::finishIntro)),
            nullptr
        ));
    }

    void finishIntro() {
        if(m_fields->intro) {
            m_fields->intro->removeFromParentAndCleanup(true);
            m_fields->intro=nullptr;
        }
        Mod::get()->setSavedValue("hello-shown",true);
    }
};
