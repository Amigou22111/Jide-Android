#pragma once
#include <Geode/Geode.hpp>
using namespace geode::prelude;

class PreviewLayer : public CCLayer {
public:
    static void show(LevelEditorLayer* ed);
    static void show(LevelEditorLayer* ed, int styleIndex);
    static void show(LevelEditorLayer* ed, int styleIndex, int colorIndex, float intensity);
    static void hide();
    static PreviewLayer* get();
private:
    static PreviewLayer* s_instance;
};