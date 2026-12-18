#include "PreviewLayer.hpp"
#include "DecoManager.hpp"
PreviewLayer* PreviewLayer::s_instance = nullptr;
PreviewLayer* PreviewLayer::get() { return s_instance; }
void PreviewLayer::show(LevelEditorLayer* ed, int styleIndex, int colorIndex, float intensity) {
    if (!ed) return;
    if (s_instance) hide();
    auto* layer = new PreviewLayer();
    if (!layer || !layer->init()) { delete layer; return; }
    s_instance = layer;
    layer->autorelease();
    ed->addChild(layer, 1500);
    DecoManager::renderPreview(layer, styleIndex, colorIndex, intensity);
}
void PreviewLayer::hide() {
    if (!s_instance) return;
    auto* l = s_instance; s_instance = nullptr;
    l->removeFromParentAndCleanup(true);
}
