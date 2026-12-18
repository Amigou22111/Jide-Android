#pragma once
#include <Geode/Geode.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct DecoRule {
    std::vector<int> sourceIDs, decoIDs;
    cocos2d::CCPoint offset = {0.f, 0.f};
    float minScale = 1.f, maxScale = 1.f;
    float minRotation = 0.f, maxRotation = 0.f;
    bool useColor = false;
    int colorChannel = 1;
};

struct AmbienceConfig {
 bool enabled=true; cocos2d::ccColor3B bgColor={10,10,20}, groundColor={20,20,40}, lineColor={60,60,100};
 std::vector<int> ambientObjects; cocos2d::CCPoint ambientOffset={0,80};
 float ambientScaleMin=1.f, ambientScaleMax=1.5f; int ambientCount=8; float ambientOpacity=120.f;
};
struct SyncConfig {
 bool enabled=true; float bpm=140.f; cocos2d::ccColor3B pulseColor={255,80,255};
 float pulseDuration=.5f, pulseFadeIn=0.f, pulseHold=.2f, pulseFadeOut=.3f;
 int pulseChannel=1; bool createBgTrigger=true, createGroundTrigger=true, createPulseTrigger=true;
};
struct DecoStyle {
    std::string name;
    std::vector<DecoRule> rules;
    AmbienceConfig ambience;
    SyncConfig sync;
    static std::optional<DecoStyle> parse(std::string_view json);
};
