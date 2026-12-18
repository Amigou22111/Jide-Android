#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace geode::prelude;

static const ccColor3B kPalette[10] = {
    {255,255,255}, {255,80,80}, {80,255,80}, {80,160,255}, {255,220,80},
    {255,80,255}, {80,255,220}, {255,140,60}, {160,80,255}, {120,255,120}
};

std::vector<DecoStyle> DecoManager::getBuiltinStyles() {
 struct D { const char* n; std::vector<int> deco; CCPoint off; ccColor3B bg,gr,ln; std::vector<int> amb; int count; float y,op; ccColor3B pulse; float dur,hold,fade; int channel; };
 const std::vector<D> defs={
 {"NIGHTMARE",{8,39,154},{0,15},{20,5,5},{40,10,10},{120,20,20},{48,49,129},6,90,110,{255,40,40},.4f,.15f,.25f,1},
 {"NEON",{1050,1051,1058},{0,10},{5,5,25},{15,15,50},{40,200,255},{1330,1331,1332},10,120,150,{80,220,255},.5f,.2f,.3f,2},
 {"CANDY",{50,51,52},{0,18},{60,20,50},{90,30,80},{255,150,220},{50,51,52,53},8,80,130,{255,120,220},.45f,.2f,.25f,1},
 {"VOLTAGE",{1021,1022,1330},{0,12},{10,20,30},{20,40,60},{255,220,80},{1021,1022,1330},8,100,140,{255,240,120},.35f,.1f,.25f,3},
 {"FROST",{18,19,20},{0,14},{20,40,60},{40,80,120},{180,240,255},{129,130,131},8,110,150,{200,250,255},.5f,.2f,.3f,2},
 {"FORTRESS",{1140,1142,1143},{0,16},{30,25,20},{60,50,40},{200,180,150},{48,49,129},6,85,120,{255,200,120},.45f,.2f,.25f,1},
 {"SKYLINE",{129,130,131},{0,20},{10,15,35},{20,30,70},{120,180,255},{129,130,131,1330},10,130,160,{150,200,255},.55f,.25f,.3f,2},
 {"MOONLIT",{1058,1059,1060},{0,12},{15,10,30},{30,20,60},{160,130,255},{1058,1059,1060,1331},9,120,145,{180,150,255},.6f,.25f,.35f,4}};
 std::vector<DecoStyle> out;
 for(auto const& d:defs){ DecoStyle s; s.name=d.n; DecoRule r; r.sourceIDs={1,2,3}; r.decoIDs=d.deco; r.offset=d.off; r.minScale=.8f; r.maxScale=1.2f; r.minRotation=-15; r.maxRotation=15; s.rules.push_back(r);
 s.ambience.bgColor=d.bg; s.ambience.groundColor=d.gr; s.ambience.lineColor=d.ln; s.ambience.ambientObjects=d.amb; s.ambience.ambientCount=d.count; s.ambience.ambientOffset={0,d.y}; s.ambience.ambientOpacity=d.op;
 s.sync.pulseColor=d.pulse; s.sync.pulseDuration=d.dur; s.sync.pulseHold=d.hold; s.sync.pulseFadeOut=d.fade; s.sync.pulseChannel=d.channel; out.push_back(s); }
 return out;
}
std::vector<DecoStyle> DecoManager::loadStyles() {
    // The built-in set is authoritative: this prevents old JSON presets from
    // reintroducing object IDs that are not in the verified GD 2.2 allowlist.
    return getBuiltinStyles();
}

CCSprite* DecoManager::getDecoSprite(int decoID) {
    if (auto* toolbox = ObjectToolbox::sharedState()) {
        auto const* name = toolbox->intKeyToFrame(decoID);
        if (name && *name) {
            if (auto* sprite = CCSprite::createWithSpriteFrameName(name)) return sprite;
        }
    }
    if (auto* obj = GameObject::createWithKey(decoID)) {
        auto* tex = obj->getTexture();
        if (tex) {
            auto* spr = CCSprite::createWithTexture(tex);
            obj->release();
            if (spr) return spr;
        } else {
            obj->release();
        }
    }
    return nullptr;
}

static int decoCountFor(const std::vector<int>& ids, float intensity) {
    if (intensity <= 0.f || ids.empty()) return 0;
    int n = (int)std::ceil(ids.size() * intensity);
    if (n < 1) n = 1;
    if (n > (int)ids.size()) n = (int)ids.size();
    return n;
}

void DecoManager::renderPreview(PreviewLayer* layer, int styleIndex, int colorIndex, float intensity) {
    if (!layer) return;
    layer->removeAllChildren();
    if (intensity <= 0.f) return;
    auto* ed = LevelEditorLayer::get();
    if (!ed) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    int idx = std::clamp(styleIndex, 0, (int)styles.size() - 1);
    auto& style = styles[idx];
    auto* ui = EditorUI::get();
    auto* selected = ui ? ui->getSelectedObjects() : nullptr;
    if (!selected) return;
    float minX=std::numeric_limits<float>::max(), maxX=std::numeric_limits<float>::lowest();
    for(unsigned i=0;i<selected->count();++i){ auto* o=typeinfo_cast<GameObject*>(selected->objectAtIndex(i)); if(o){minX=std::min(minX,o->getPositionX());maxX=std::max(maxX,o->getPositionX());}}
    if(minX==std::numeric_limits<float>::max()) return;
    bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            int cnt = decoCountFor(rule.decoIDs, intensity);
            for (int k = 0; k < cnt; ++k) {
                int decoID = rule.decoIDs[k];
                auto* spr = getDecoSprite(decoID);
                if (!spr) continue;
                float sc = fixed ? 1.0f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rt = fixed ? 0.0f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                spr->setPosition(obj->getPosition() + rule.offset);
                spr->setScale(sc);
                spr->setRotation(rt);
                if (colorIndex > 0 && colorIndex < 10) spr->setColor(kPalette[colorIndex]);
                layer->addChild(spr);
            }
        }
    }
}

void DecoManager::applyAmbience(LevelEditorLayer* ed, const AmbienceConfig& amb, float minX, float maxX) {
 if(!ed || !amb.enabled) return;
 auto tint=[&](int id, ccColor3B c){ auto* o=ed->createObject(id,{minX-200.f,0.f},false); if(o) o->setColor(c); /* TODO: serialized trigger color fields are not exposed by current SDK. */ };
 tint(899,amb.bgColor); tint(901,amb.groundColor); tint(915,amb.lineColor);
 if(amb.ambientObjects.empty()) return;
 int n=std::clamp(amb.ambientCount,0,200); float span=std::max(0.f,maxX-minX);
 for(int i=0;i<n;++i){ int id=amb.ambientObjects[(size_t)i%amb.ambientObjects.size()];
 float x=span<10.f ? minX+i*35.f : minX+span*(float(i)/std::max(1,n-1));
 auto* o=ed->createObject(id,{x,amb.ambientOffset.y},false); if(!o) continue;
 o->setScale(geode::utils::random::generate<float>(std::min(amb.ambientScaleMin,amb.ambientScaleMax),std::max(amb.ambientScaleMin,amb.ambientScaleMax)));
 o->setOpacity((GLubyte)std::clamp(amb.ambientOpacity,0.f,255.f));
 }
}
void DecoManager::applySyncEffects(LevelEditorLayer* ed,const SyncConfig& sync,float minX,float maxX){
 if(!ed || !sync.enabled || maxX<minX) return;
 auto add=[&](int id,CCPoint p){auto* o=ed->createObject(id,p,false);if(o)o->setColor(sync.pulseColor); /* TODO: pulseTargetType/colorID/fade fields are unavailable in current SDK headers. */};
 if(sync.createBgTrigger)add(899,{minX-200.f,0});
 if(sync.createGroundTrigger)add(901,{minX-200.f,0});
 if(sync.createPulseTrigger)add(1007,{minX,0});
}
void DecoManager::applyToSelection(LevelEditorLayer* ed, int styleIndex, int colorIndex, float intensity) {
    if (!ed || intensity <= 0.f) return;
    auto* ui = EditorUI::get();
    auto* selected = ui ? ui->getSelectedObjects() : nullptr;
    if (!selected || selected->count() == 0) {
        Notification::create("Select objects first")->show();
        return;
    }
    auto styles = loadStyles();
    if (styles.empty()) return;
    int idx = std::clamp(styleIndex, 0, (int)styles.size() - 1);
    auto& style = styles[idx];
    if (ui) ui->createUndoObject(UndoCommand::New, true);
    bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            int cnt = decoCountFor(rule.decoIDs, intensity);
            for (int k = 0; k < cnt; ++k) {
                int decoID = rule.decoIDs[k];
                float sc = fixed ? 1.0f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rt = fixed ? 0.0f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                CCPoint pos = obj->getPosition() + rule.offset;
                bool occupied = false;
                auto* allObjects = ed->getAllObjects();
                if (allObjects) {
                    for (unsigned j = 0; j < allObjects->count(); ++j) {
                        auto* existing = static_cast<GameObject*>(allObjects->objectAtIndex(j));
                        if (existing && ccpDistance(existing->getPosition(), pos) < 5.f) {
                            occupied = true;
                            break;
                        }
                    }
                }
                if (occupied) continue;
                auto* created = ed->createObject(decoID, pos, false);
                if (created) {
                    created->setScale(sc);
                    created->setRotation(rt);
                    if (colorIndex > 0 && colorIndex < 10) created->setColor(kPalette[colorIndex]);
                }
            }
        }
    }
    if(Mod::get()->getSavedValue<bool>("ambience",true) && style.ambience.enabled) applyAmbience(ed,style.ambience,minX,maxX);
    if(Mod::get()->getSavedValue<bool>("sync",true) && style.sync.enabled) applySyncEffects(ed,style.sync,minX,maxX);
}
