#include "PreviewLayer.hpp"
#include "DecoManager.hpp"

PreviewLayer* PreviewLayer::s_instance = nullptr;
PreviewLayer* PreviewLayer::get() { return s_instance; }

void PreviewLayer::show(LevelEditorLayer* ed, int styleIndex) {
    if (s_instance || !ed) return;
    auto* layer = new PreviewLayer();
    if (!layer || !layer->init()) { delete layer; return; }
    s_instance = layer;
    layer->autorelease();
    ed->addChild(layer, 1000);
    DecoManager::renderPreview(layer, styleIndex);
}
void PreviewLayer::hide() {
    if (!s_instance) return;
    auto* layer = s_instance;
    s_instance = nullptr;
    layer->removeFromParentAndCleanup(true);
}