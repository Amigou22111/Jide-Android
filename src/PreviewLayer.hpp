#pragma once
#include <Geode/Geode.hpp>
using namespace geode::prelude;

class PreviewLayer : public CCLayer {
public:
    static void show(LevelEditorLayer* ed, int styleIndex = 0);
    static void hide();
    static PreviewLayer* get();
private:
    static PreviewLayer* s_instance;
};