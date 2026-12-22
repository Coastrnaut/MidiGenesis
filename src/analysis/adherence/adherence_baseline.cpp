// MG-2632 (extends MG-668, AC-2): the omitted-target baseline of an adherence instrument report (see brief_adherence.h).
#include <cmath>
#include <string>

#include "midigenesis/analysis/brief_adherence.h"

namespace mg::analysis {

namespace {

// Whether a requested text equals the value a song has with the target omitted.
bool equalsDefault(const std::string& field, const std::string& requested) {
    if (field == "tempo") {
        try {
            std::size_t used = 0;
            const double v = std::stod(requested, &used);
            return used == requested.size() && std::fabs(v - kDefaultTempoBpm) < 1e-9;
        } catch (...) {
            return false;
        }
    }
    if (field == "metre") return requested == kDefaultMetre;
    if (field == "key") return requested == kDefaultKey;
    return false;  // length and sections have no default a song gets without a target
}

Json defaultOf(const std::string& field) {
    if (field == "tempo") return Json(kDefaultTempoBpm);
    if (field == "metre") return Json(kDefaultMetre);
    return Json(kDefaultKey);
}

}  // namespace

Json adherenceBaselineJson(const Json& report) {
    Json out = Json::object();
    Json defaults = Json::object();
    defaults["tempo"] = Json(kDefaultTempoBpm);
    defaults["metre"] = Json(kDefaultMetre);
    defaults["key"] = Json(kDefaultKey);
    out["defaults"] = std::move(defaults);
    out["note"] = Json(
        "the values a song has when its plan states no TEMPO, METER or KEY; a target equal to one of them is met without being "
        "asked for, so it is counted apart; no verdict changes");
    Json fields = Json::array();
    int given = 0, passed = 0, givenBeyond = 0, passedBeyond = 0;
    for (const char* part : {"plan_vs_brief", "score_vs_plan"}) {
        if (!report.contains(part) || !report[part].isObject()) continue;
        for (const auto& [name, f] : report[part].asObject()) {
            if (!f.isObject() || !f["given"].isBool() || !f["given"].asBool()) continue;
            const bool ok = f["pass"].isBool() && f["pass"].asBool();
            const std::string requested = f["requested"].isString() ? f["requested"].asString() : std::string();
            const bool isDefault = equalsDefault(name, requested);
            ++given;
            if (ok) ++passed;
            if (!isDefault) {
                ++givenBeyond;
                if (ok) ++passedBeyond;
            }
            if (name == "tempo" || name == "metre" || name == "key") {
                Json e = Json::object();
                e["part"] = Json(part);
                e["field"] = Json(name);
                e["requested"] = Json(requested);
                e["default"] = defaultOf(name);
                e["target_is_default"] = Json(isDefault);
                e["pass"] = f["pass"].isBool() ? Json(f["pass"].asBool()) : Json();
                fields.push(std::move(e));
            }
        }
    }
    out["fields"] = std::move(fields);
    Json a = Json::object();
    a["given"] = Json(given);
    a["passed"] = Json(passed);
    a["given_beyond_default"] = Json(givenBeyond);
    a["passed_beyond_default"] = Json(passedBeyond);
    out["attainment"] = std::move(a);
    return out;
}

}  // namespace mg::analysis
