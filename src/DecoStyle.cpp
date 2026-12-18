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
bool readBool(matjson::Value const& v, bool d) { auto x=v.asBool(); return x ? x.unwrap() : d; }
int readInt(matjson::Value const& v, int d) { auto x=v.asInt(); return x ? (int)x.unwrap() : d; }
cocos2d::ccColor3B readColor(matjson::Value const& v, cocos2d::ccColor3B d) {
 if(!v.isArray()) return d; auto a=v.asArray(); if(!a || a.unwrap().size()<3) return d;
 return {(GLubyte)std::clamp(readInt(a.unwrap()[0],d.r),0,255),(GLubyte)std::clamp(readInt(a.unwrap()[1],d.g),0,255),(GLubyte)std::clamp(readInt(a.unwrap()[2],d.b),0,255)};
}
\nstd::optional<DecoStyle> DecoStyle::parse(std::string_view json) {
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
    auto const& a=root["ambience"];
    style.ambience.enabled=readBool(a["enabled"],true);
    style.ambience.bgColor=readColor(a["bgColor"],style.ambience.bgColor);
    style.ambience.groundColor=readColor(a["groundColor"],style.ambience.groundColor);
    style.ambience.lineColor=readColor(a["lineColor"],style.ambience.lineColor);
    style.ambience.ambientObjects=readIDs(a["ambientObjects"]);
    auto ao=a["ambientOffset"].asArray(); if(ao && ao.unwrap().size()>=2) style.ambience.ambientOffset={readFloat(ao.unwrap()[0],0),readFloat(ao.unwrap()[1],80)};
    style.ambience.ambientScaleMin=readFloat(a["ambientScaleMin"],1);
    style.ambience.ambientScaleMax=readFloat(a["ambientScaleMax"],1.5f);
    style.ambience.ambientCount=std::clamp(readInt(a["ambientCount"],8),0,200);
    style.ambience.ambientOpacity=std::clamp(readFloat(a["ambientOpacity"],120),0.f,255.f);
    auto const& y=root["sync"];
    style.sync.enabled=readBool(y["enabled"],true); style.sync.bpm=readFloat(y["bpm"],140);
    style.sync.pulseColor=readColor(y["pulseColor"],style.sync.pulseColor);
    style.sync.pulseDuration=readFloat(y["pulseDuration"],.5f); style.sync.pulseFadeIn=readFloat(y["pulseFadeIn"],0);
    style.sync.pulseHold=readFloat(y["pulseHold"],.2f); style.sync.pulseFadeOut=readFloat(y["pulseFadeOut"],.3f);
    style.sync.pulseChannel=std::clamp(readInt(y["pulseChannel"],1),1,4);
    style.sync.createBgTrigger=readBool(y["createBgTrigger"],true);
    style.sync.createGroundTrigger=readBool(y["createGroundTrigger"],true);
    style.sync.createPulseTrigger=readBool(y["createPulseTrigger"],true);
    if (style.rules.empty()) return std::nullopt;
    return style;
}
