#pragma once
#include <Geode/Geode.hpp>
#include "DecoStyle.hpp"
#include <vector>
using namespace geode::prelude;

class PreviewLayer;
class DecoManager {
public:
    static std::vector<DecoStyle> loadStyles();
    static ccColor3B colorForIndex(int colorIndex);
    static void renderPreview(PreviewLayer* layer, int styleIndex = 0, int colorIndex = 0, float intensity = 1.0f);
    static void applyToSelection(LevelEditorLayer* ed, int styleIndex = 0, int colorIndex = 0, float intensity = 1.0f);
    static void renderOne(CCNode* parent, int decoID, CCPoint pos, float scale, float rot, bool preview);
};