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
        float minScale, maxScale;
    };
    const std::vector<Def> defs = {
        {"Neon", {1,2,3}, {8,88,132}, {0,15}, 0.8f, 1.2f},
        {"Classic", {1,2,3}, {48,50,227}, {0,20}, 0.9f, 1.1f},
        {"Minimal", {1,2,3}, {39,103,158}, {0,10}, 1.0f, 1.0f},
        {"Nightmare", {1,2,3,1893,1894}, {177,178,88,154}, {0,15}, 0.7f, 1.0f},
        {"Candy", {1,2,3}, {50,51,52,132,133}, {0,18}, 0.8f, 1.1f},
        {"Voltage", {1,2,3}, {157,158,159,183,184}, {0,12}, 0.9f, 1.2f},
        {"Frost", {1,2,3,4,5,6,7,83,502}, {48,49,129,130,131,227,228}, {0,16}, 0.85f, 1.15f},
        {"Fortress", {1,2,3,1895,1896,1897,1898}, {180,181,182,185,186,187,188,191,192,198,199}, {0,14}, 0.8f, 1.1f}
    };
    for (auto const& d : defs) {
        DecoStyle s;
        s.name = d.name;
        DecoRule r;
        r.sourceIDs = d.source;
        r.decoIDs = d.deco;
        r.offset = d.offset;
        r.minScale = d.minScale;
        r.maxScale = d.maxScale;
        r.minRotation = -15.f;
        r.maxRotation = 15.f;
        s.rules.push_back(std::move(r));
        out.push_back(std::move(s));
    }
    return out;
}

std::vector<DecoStyle> DecoManager::loadStyles() {
    std::vector<DecoStyle> styles;
    auto dir = Mod::get()->getResourcesDir() / "styles";
    if (asp::fs::exists(dir)) {
        auto it = asp::fs::iterDir(dir);
        if (it) {
            for (auto res : it.unwrap()) {
                if (!res) continue;
                auto& entry = res.unwrap();
                if (!entry.isFile()) continue;
                auto path = entry.path;
                if (path.extension() != ".json") continue;
                auto content = geode::utils::file::readString(path);
                if (!content) continue;
                auto st = DecoStyle::parse(content.unwrap());
                if (st && !st->name.empty()) styles.push_back(std::move(*st));
            }
        }
    }
    if (styles.size() < 8) {
        auto built = getBuiltinStyles();
        for (auto& b : built) {
            bool exists = false;
            for (auto& s : styles) if (s.name == b.name) { exists = true; break; }
            if (!exists) styles.push_back(std::move(b));
            if (styles.size() >= 8) break;
        }
    }
    return styles;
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
            int cnt = std::min(3, decoCountFor(rule.decoIDs, intensity));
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
