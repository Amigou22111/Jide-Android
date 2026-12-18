#pragma once
#include <Geode/Geode.hpp>
using namespace geode::prelude;
class PreviewLayer : public CCLayer {
public:
    static void show(LevelEditorLayer* ed, int styleIndex = 0, int colorIndex = 0, float intensity = 1.0f);
    static void hide();
    static PreviewLayer* get();
private:
    static PreviewLayer* s_instance;
};
