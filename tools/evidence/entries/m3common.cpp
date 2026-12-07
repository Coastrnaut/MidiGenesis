// See m3common.h.
#include "m3common.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mgevidence::entries::m3 {

using mg::Json;

void Reader::exclude(const std::string& unit, const std::string& reason) {
    Json e = Json::object();
    e["unit"] = Json(unit);
    e["reason"] = Json(reason);
    out.exclusions.push(e);
}

Call Reader::call(const Json& number, const std::string& unit) {
    Call c;
    c.unit = unit;
    if (!number.isInt()) {
        c.refused = "recorded.unlisted";
        c.path = "recorded/call-unknown.json";
        return c;
    }
    const auto e = in.recorded->envelopeOfCall(number.asInt());
    c.path = e.path;
    c.refused = e.refused;
    c.exit = e.exit;
    c.env = e.envelope;
    return c;
}

std::string Reader::status(const Call& c, const std::string& refusedWord) {
    if (!c.refused.empty()) {
        exclude(c.unit, "recorded input " + c.refused);
        out.technicalFailures.push(technicalFailure(c.path, c.refused));
        return "excluded:recorded_input";
    }
    if (c.timeout()) {
        exclude(c.unit, "timeout");
        return "excluded:timeout";
    }
    const std::string n = std::to_string(c.code());
    if (!c.env) {
        exclude(c.unit, "crash exit " + n);
        return "excluded:exit " + n;
    }
    return c.code() == 0 ? "" : refusedWord + ":exit " + n;
}

const Json& Reader::result(const Call& c, const std::string& what) const {
    if (!c.env)
        throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                            "required key result missing in " + c.path + " (" + what + ": exit 0 without an envelope)");
    return needObject(*c.env, "result", "", c.path);
}

bool pyEq(const Json& a, const Json& b) {
    const bool an = a.isNumber() || a.isBool(), bn = b.isNumber() || b.isBool();
    if (an && bn) {
        if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
        if (a.isBool() && b.isBool()) return a.asBool() == b.asBool();
        return mg::xstats::pyNumber(a) == mg::xstats::pyNumber(b);
    }
    if (a.isArray() && b.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!pyEq(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject() && b.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, v] : a.asObject())
            if (!b.contains(k) || !pyEq(v, b[k])) return false;
        return true;
    }
    return a == b;
}

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

std::vector<double> numList(const Json& a) {
    std::vector<double> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(x.asDouble());
    return v;
}

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Json pyNum(double x, bool asInt) { return asInt ? Json(static_cast<std::int64_t>(x)) : Json(x); }

std::string gfmt(const Json& v) {
    if (v.isInt()) return std::to_string(v.asInt());
    return mg::xstats::pyFormatG(v.asDouble());
}

}  // namespace mgevidence::entries::m3
