#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <algorithm>

std::vector<DecoStyle> DecoManager::loadStyles() {
    // Style parsing is provided by DecoStyle; return an empty collection until a
    // style resource can be read from the active mod resource directory.
    return {};
}

void DecoManager::renderOne(CCNode* parent, int decoID, CCPoint pos, float scale, float rot, bool preview) {
    if (!parent) return;
    if (preview) {
        auto* frame = ObjectToolbox::sharedState()->frameForObject(decoID);
        if (!frame) return;
        auto* spr = CCSprite::createWithSpriteFrame(frame);
        if (!spr) return;
        spr->setPosition(pos);
        spr->setScale(scale);
        spr->setRotation(rot);
        parent->addChild(spr);
    } else {
        auto* ed = EditorLayer::get();
        if (ed) ed->createObject(decoID, pos);
    }
}

void DecoManager::renderPreview(PreviewLayer* layer) {
    auto* ed = EditorLayer::get();
    if (!ed || !layer) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    auto const& style = styles.front();
    auto* selected = ed->m_selectedObjects;
    if (!selected) return;
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = static_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto const& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            for (int decoID : rule.decoIDs) {
                auto pos = obj->getPosition() + rule.offset;
                bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
                float scale = fixed ? 1.f : geode::utils::random::get<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::get<float>(rule.minRotation, rule.maxRotation);
                renderOne(layer, decoID, pos, scale, rot, true);
            }
        }
    }
}

void DecoManager::applyToSelection(EditorLayer* ed) {
    if (!ed) return;
    auto* selected = ed->m_selectedObjects;
    if (!selected) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    auto const& style = styles.front();
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = static_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto const& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            for (int decoID : rule.decoIDs) {
                auto pos = obj->getPosition() + rule.offset;
                bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
                float scale = fixed ? 1.f : geode::utils::random::get<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::get<float>(rule.minRotation, rule.maxRotation);
                renderOne(ed, decoID, pos, scale, rot, false);
            }
        }
    }
}