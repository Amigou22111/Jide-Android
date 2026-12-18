#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

static const ccColor3B kPalette[10] = {
    {255,255,255}, {255,80,80}, {80,255,80}, {80,160,255}, {255,220,80},
    {255,80,255}, {80,255,220}, {255,140,60}, {160,80,255}, {120,255,120}
};

std::vector<DecoStyle> DecoManager::getBuiltinStyles() {
    std::vector<DecoStyle> out;
    struct Def {
        const char* name;
        std::vector<int> source;
        std::vector<int> deco;
        CCPoint offset;
    };
    const std::vector<Def> defs = {
        {"Nightmare", {1,2,3}, {8,39,154}, {0,15}},
        {"Neon", {1,2,3}, {1050,1051,1058}, {0,10}},
        {"Candy", {1,2,3}, {50,51,52}, {0,18}},
        {"Voltage", {1,2,3}, {1021,1022,1330}, {0,12}},
        {"Frost", {1,2,3}, {18,19,20}, {0,14}},
        {"Fortress", {1,2,3}, {1140,1142,1143}, {0,16}},
        {"Skyline", {1,2,3}, {129,130,131}, {0,20}},
        {"Moonlit", {1,2,3}, {1058,1059,1060}, {0,12}}
    };
    for (auto const& d : defs) {
        DecoStyle s;
        s.name = d.name;
        DecoRule r;
        r.sourceIDs = d.source;
        r.decoIDs = d.deco;
        r.offset = d.offset;
        r.minScale = 0.9f;
        r.maxScale = 1.1f;
        r.minRotation = -10.f;
        r.maxRotation = 10.f;
        s.rules.push_back(std::move(r));
        out.push_back(std::move(s));
    }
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
}
