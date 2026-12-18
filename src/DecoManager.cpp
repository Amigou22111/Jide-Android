#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>
#include <algorithm>

std::vector<DecoStyle> DecoManager::loadStyles() {
    std::vector<DecoStyle> styles;
    auto dir = Mod::get()->getResourcesDir() / "styles";
    if (!asp::fs::exists(dir)) return styles;
    auto entries = asp::fs::readDirectory(dir);
    if (!entries) {
        log::warn("Unable to read deco styles directory: {}", entries.unwrapErr());
        return styles;
    }
    for (auto const& entry : entries.unwrap()) {
        if (entry.extension() != ".json") continue;
        auto content = geode::utils::file::readString(entry);
        if (!content) {
            log::warn("Unable to read deco style {}", entry.string());
            continue;
        }
        auto parsed = matjson::parse(content.unwrap());
        if (!parsed) {
            log::warn("Invalid deco style JSON {}: {}", entry.string(), parsed.unwrapErr());
            continue;
        }
        auto style = DecoStyle::parse(content.unwrap());
        if (style) styles.push_back(std::move(*style));
    }
    return styles;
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
        auto* ed = LevelEditorLayer::get();
        if (ed) ed->createObject(decoID, pos);
    }
}

void DecoManager::renderPreview(PreviewLayer* layer, int styleIndex) {
    auto* ed = LevelEditorLayer::get();
    if (!ed || !layer) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    if (styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
    auto const& style = styles[static_cast<size_t>(styleIndex)];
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
                float scale = fixed ? 1.f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                renderOne(layer, decoID, pos, scale, rot, true);
            }
        }
    }
}

void DecoManager::applyToSelection(LevelEditorLayer* ed, int styleIndex) {
    if (!ed) return;
    auto* selected = ed->m_selectedObjects;
    if (!selected) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    if (styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
#include "DecoManager.hpp"
#include "PreviewLayer.hpp"
#include <Geode/utils/random.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>
#include <algorithm>

std::vector<DecoStyle> DecoManager::loadStyles() {
    std::vector<DecoStyle> styles;
    auto dir = Mod::get()->getResourcesDir() / "styles";
    if (!asp::fs::exists(dir)) return styles;
    auto entries = asp::fs::readDirectory(dir);
    if (!entries) {
        log::warn("Unable to read deco styles directory: {}", entries.unwrapErr());
        return styles;
    }
    for (auto const& entry : entries.unwrap()) {
        if (entry.extension() != ".json") continue;
        auto content = geode::utils::file::readString(entry);
        if (!content) {
            log::warn("Unable to read deco style {}", entry.string());
            continue;
        }
        auto parsed = matjson::parse(content.unwrap());
        if (!parsed) {
            log::warn("Invalid deco style JSON {}: {}", entry.string(), parsed.unwrapErr());
            continue;
        }
        auto style = DecoStyle::parse(content.unwrap());
        if (style) styles.push_back(std::move(*style));
    }
    return styles;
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
        auto* ed = LevelEditorLayer::get();
        if (ed) ed->createObject(decoID, pos);
    }
}

void DecoManager::renderPreview(PreviewLayer* layer, int styleIndex) {
    auto* ed = LevelEditorLayer::get();
    if (!ed || !layer) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    if (styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
    auto const& style = styles[static_cast<size_t>(styleIndex)];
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
                float scale = fixed ? 1.f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                renderOne(layer, decoID, pos, scale, rot, true);
            }
        }
    }
}

void DecoManager::applyToSelection(LevelEditorLayer* ed, int styleIndex) {
    if (!ed) return;
    auto* selected = ed->m_selectedObjects;
    if (!selected) return;
    auto styles = loadStyles();
    if (styles.empty()) return;
    if (styleIndex < 0 || static_cast<size_t>(styleIndex) >= styles.size()) return;
    auto const& style = styles[static_cast<size_t>(styleIndex)];
    if (auto* editorUI = EditorUI::get()) {
        editorUI->createUndoObject(UndoCommand::Create, true);
    }
    if (auto* editorUI = EditorUI::get()) {
        editorUI->createUndoObject(UndoCommand::Create, true);
    }
    for (unsigned i = 0; i < selected->count(); ++i) {
        auto* obj = static_cast<GameObject*>(selected->objectAtIndex(i));
        if (!obj) continue;
        for (auto const& rule : style.rules) {
            if (std::find(rule.sourceIDs.begin(), rule.sourceIDs.end(), obj->m_objectID) == rule.sourceIDs.end()) continue;
            for (int decoID : rule.decoIDs) {
                auto pos = obj->getPosition() + rule.offset;
                bool fixed = Mod::get()->getSavedValue<bool>("fixed-mode");
                float scale = fixed ? 1.f : geode::utils::random::generate<float>(rule.minScale, rule.maxScale);
                float rot = fixed ? 0.f : geode::utils::random::generate<float>(rule.minRotation, rule.maxRotation);
                renderOne(ed, decoID, pos, scale, rot, false);
            }
        }
    }
}