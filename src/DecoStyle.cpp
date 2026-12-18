#include "DecoStyle.hpp"
#include <matjson.hpp>
#include <algorithm>

namespace {
std::vector<int> readIDs(matjson::Value const& value) {
    std::vector<int> out;
    if (!value.isArray()) return out;
    auto values = value.asArray();
    if (!values) return out;
    for (auto const& item : values.unwrap()) {
        auto id = item.asInt();
        if (id) out.push_back(static_cast<int>(id.unwrap()));
    }
    return out;
}
float readFloat(matjson::Value const& value, float fallback) {
    auto number = value.asFloat();
    return number ? number.unwrap() : fallback;
}
}

std::optional<DecoStyle> DecoStyle::parse(std::string_view json) {
    auto parsed = matjson::parse(json);
    if (!parsed) return std::nullopt;
    auto root = parsed.unwrap();
    if (!root.isObject() || !root["name"].isString() || !root["rules"].isArray())
        return std::nullopt;

    DecoStyle style;
    auto name = root["name"].asString();
    if (!name) return std::nullopt;
    style.name = name.unwrap();

    auto rules = root["rules"].asArray();
    if (!rules) return std::nullopt;
    for (auto const& value : rules.unwrap()) {
        if (!value.isObject()) continue;
        DecoRule rule;
        rule.sourceIDs = readIDs(value["sourceIDs"]);
        rule.decoIDs = readIDs(value["decoIDs"]);
        if (rule.sourceIDs.empty() || rule.decoIDs.empty()) continue;

        auto offset = value["offset"].asArray();
        if (offset && offset.unwrap().size() >= 2) {
            rule.offset.x = readFloat(offset.unwrap()[0], 0.f);
            rule.offset.y = readFloat(offset.unwrap()[1], 0.f);
        }
        auto scale = value["scale"].asArray();
        if (scale && scale.unwrap().size() >= 2) {
            rule.minScale = readFloat(scale.unwrap()[0], 1.f);
            rule.maxScale = readFloat(scale.unwrap()[1], 1.f);
        }
        auto rotation = value["rotation"].asArray();
        if (rotation && rotation.unwrap().size() >= 2) {
            rule.minRotation = readFloat(rotation.unwrap()[0], 0.f);
            rule.maxRotation = readFloat(rotation.unwrap()[1], 0.f);
        }
        auto useColor = value["useColor"].asBool();
        if (useColor) rule.useColor = useColor.unwrap();
        auto channel = value["colorChannel"].asInt();
        if (channel) rule.colorChannel = std::clamp(static_cast<int>(channel.unwrap()), 1, 4);
        style.rules.push_back(std::move(rule));
    }
    if (style.rules.empty()) return std::nullopt;
    return style;
}
