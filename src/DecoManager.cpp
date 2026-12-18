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
    struct Def { const char* name; std::vector<int> deco; };
    std::vector<Def> defs = {
        {"Nightmare", {211,212,213,1155,1156}},
        {"Neon",      {1330,1331,1332,503,504}},
        {"Candy",     {505,1814,1815,211,212}},
        {"Voltage",   {213,1155,1156,1330,1331}},
        {"Frost",     {1332,503,504,505,1814}},
        {"Fortress",  {1815,211,212,213,1155}},
        {"Skyline",   {1156,1330,1331,1332,503}},
        {"Moonlit",   {504,505,1814,1815,211}}
    };
    for (auto& d : defs) {
        DecoStyle s;
        s.name = d.name;
        DecoRule r;
        r.sourceIDs = {1,2,3,4,5,6,7,8,9,10};
        r.decoIDs = d.deco;
        r.offset = CCPoint(0, 15);
        r.minScale = 0.8f;
        r.maxScale = 1.2f;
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
    auto* fallback = CCSprite::createWithSpriteFrameName("square01_001.png");
    if (fallback) fallback->setColor({200,200,200});
    return fallback;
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
