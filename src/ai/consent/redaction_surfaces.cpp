#include "midigenesis/ai/redaction_surfaces.h"

namespace mg::ai {

std::string redactSurfaceText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report) {
    return redactText(text, p, report);
}

Json redactionParity(const std::vector<PlantedValue>& planted, const std::vector<SurfaceText>& surfaces, const std::string& shared) {
    Json list = Json::array();
    Json leaking = Json::array();
    bool allEqual = true;
    for (const auto& s : surfaces) {
        Json leaked = Json::array();
        for (const auto& v : planted)
            if (!v.value.empty() && s.text.find(v.value) != std::string::npos) leaked.push(v.kind);
        const bool equal = s.freeText == shared;
        allEqual = allEqual && equal;
        if (leaked.size() > 0) leaking.push(s.name);
        Json e = Json::object();
        e["name"] = s.name;
        e["leaked"] = leaked;
        e["equals_shared"] = equal;
        list.push(e);
    }
    Json j = Json::object();
    j["surfaces"] = list;
    j["leaking"] = leaking;
    j["all_equal"] = allEqual;
    return j;
}

}  // namespace mg::ai
