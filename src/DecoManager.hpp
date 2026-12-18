#pragma once
#include <Geode/Geode.hpp>
#include "DecoStyle.hpp"
#include <vector>
using namespace geode::prelude;

class PreviewLayer;
class DecoManager {
public:
    static std::vector<DecoStyle> loadStyles();
    static void renderPreview(PreviewLayer* layer);
    static void applyToSelection(EditorLayer* ed);
    static void renderOne(CCNode* parent, int decoID, CCPoint pos, float scale, float rot, bool preview);
};