#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
constexpr ccColor3B kPalette[] = {
    {255, 255, 255}, {255, 80, 80}, {255, 155, 55},
    {255, 220, 65}, {120, 230, 90}, {65, 210, 220},
    {75, 135, 255}, {160, 95, 255}, {245, 100, 205}, {90, 235, 180}
};
int decoCount(DecoRule const& rule, float intensity) {
    if (intensity <= 0.f || rule.decoIDs.empty()) return 0;
    return std::clamp(static_cast<int>(std::ceil(rule.decoIDs.size() * intensity)), 1, static_cast<int>(rule.decoIDs.size()));
}
}

ccColor3B DecoManager::colorForIndex(int colorIndex) {
    if (colorIndex <= 0 || colorIndex >= static_cast<int>(std::size(kPalette))) return kPalette[0];
    return kPalette[colorIndex];
}

std::vector<DecoStyle> DecoManager::loadStyles() {
    std::vector<DecoStyle> styles;
    auto dir = Mod::get()->getResourcesDir() / "styles";
    if (!asp::fs::exists(dir)) return styles;
    auto iterator = asp::fs::iterDir(dir);
    if (!iterator) return styles;
    for (auto result : iterator.unwrap()) {
        if (!result) continue;
        auto& entry = result.unwrap();
        if (!entry.isFile()) continue;
        auto path = entry.path;
        if (path.extension() != ".json") continue;
        auto content = geode::utils::file::readString(path);
        if (!content) {
            log::warn("Unable to read deco style {}", path.string());
            continue;
        }
        auto style = DecoStyle::parse(content.unwrap());
        if (style) styles.push_back(std::move(*style));
    }
    std::sort(styles.begin(), styles.end(), [](auto const& a, auto const& b) { return a.name < b.name; });
    return styles;
}

void DecoManager::renderOne(CCNode* parent, int decoID, CCPoint pos, float scale, float rot, bool preview) {
    if (!parent) return;
    if (preview) {
        auto* object = GameObject::createWithKey(decoID);
        if (!object) return;
        auto* texture = object->getTexture();
        if (texture) {
            auto* spr = CCSprite::createWithTexture(texture);
            if (spr) {
                spr->setPosition(pos);
                spr->setScale(scale);
                spr->setRotation(rot);
                parent->addChild(spr);
            }
        }
        object->release();
    } else {
        auto* ed = LevelEditorLayer::get();
        if (ed) ed->createObject(decoID, pos, false);
    }
}

void DecoManager::renderPreview(PreviewLayer* layer, int styleIndex, int colorIndex, float intensity) {
    auto* ed = LevelEditorLayer::get();
    if (!ed || !layer || intensity <= 0.f) return;
    auto styles = loadStyles();
    if (styles.empty() || styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
    auto const& style = styles[static_cast<size_t>(styleIndex)];
    auto* editorUI = EditorUI::get();
    auto* selected = editorUI ? editorUI->getSelectedObjects() : nullptr;
    if (!selected) return;
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = static_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto const& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            int count = decoCount(rule, intensity);
            for (int n = 0; n < count; ++n) {
                int decoID = rule.decoIDs[static_cast<size_t>(n)];
                auto pos = obj->getPosition() + rule.offset;
                bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
                float scale = fixed ? 1.f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                auto childCountBefore = layer->getChildrenCount();
                renderOne(layer, decoID, pos, scale, rot, true);
                if (colorIndex > 0 && layer->getChildrenCount() > childCountBefore) {
                    auto* sprite = static_cast<CCSprite*>(layer->getChildren()->lastObject());
                    if (sprite) sprite->setColor(colorForIndex(colorIndex));
                }
            }
        }
    }
}

void DecoManager::applyToSelection(LevelEditorLayer* ed, int styleIndex, int colorIndex, float intensity) {
    if (!ed || intensity <= 0.f) return;
    auto* editorUI = EditorUI::get();
    auto* selected = editorUI ? editorUI->getSelectedObjects() : nullptr;
    if (!selected || selected->count() == 0) return;
    auto styles = loadStyles();
    if (styles.empty() || styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
    auto const& style = styles[static_cast<size_t>(styleIndex)];
    if (editorUI) editorUI->createUndoObject(UndoCommand::New, true);
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = static_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto const& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            int count = decoCount(rule, intensity);
            for (int n = 0; n < count; ++n) {
                int decoID = rule.decoIDs[static_cast<size_t>(n)];
                auto pos = obj->getPosition() + rule.offset;
                bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
                float scale = fixed ? 1.f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                auto* created = ed->createObject(decoID, pos, true);
                if (created && colorIndex > 0) created->setColor(colorForIndex(colorIndex));
                if (created) { created->setScale(scale); created->setRotation(rot); }
            }
        }
    }
}