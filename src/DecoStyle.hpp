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

struct DecoStyle {
    std::string name;
    std::vector<DecoRule> rules;
    static std::optional<DecoStyle> parse(std::string_view json);
};
