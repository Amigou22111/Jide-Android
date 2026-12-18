#pragma once
#include <Geode/Geode.hpp>
#include "DecoStyle.hpp"
#include <vector>
using namespace geode::prelude;

class PreviewLayer;
class DecoManager {
public:
    static std::vector<DecoStyle> loadStyles();
    static void renderPreview(PreviewLayer* layer, int styleIndex);
    static void applyToSelection(LevelEditorLayer* ed, int styleIndex);
    static void renderOne(CCNode* parent, int decoID, CCPoint pos, float scale, float rot, bool preview);
};