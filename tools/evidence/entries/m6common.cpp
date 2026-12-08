// See m6common.h.
#include "m6common.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <cstdio>

namespace mgevidence::entries::m6 {

using mg::Json;

Json Call::errorCode() const {
    if (!env || !env->isObject()) return Json();
    const Json& e = (*env)["error"];
    if (!e.isObject()) return Json();
    return e["code"];
}

void Reader::exclude(const std::string& unit, const std::string& reason) {
    Json e = Json::object();
    e["unit"] = Json(unit);
    e["reason"] = Json(reason);
    out.exclusions.push(e);
}

void Reader::technicalFailure(const Call& c) {
    out.technicalFailures.push(entries::technicalFailure(c.path, c.refused));
}

Call Reader::call(const Json& number) {
    Call c;
    if (!number.isInt()) {
        c.refused = "recorded.unlisted";
        c.path = "recorded/call-unknown.json";
        technicalFailure(c);
        return c;
    }
    const auto e = in.recorded->envelopeOfCall(number.asInt());
    c.path = e.path;
    c.refused = e.refused;
    c.exit = e.exit;
    c.env = e.envelope;
    if (!c.refused.empty()) technicalFailure(c);
    return c;
}

Call Reader::callOrRefuse(const Json& number, const std::string& what) {
    if (!in.recorded->hasListing())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.no_manifest", what + ": recorded.no_manifest");
    Call c;
    if (!number.isInt())
        throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted", what + ": recorded.unlisted");
    const auto e = in.recorded->envelopeOfCall(number.asInt());
    if (!e.refused.empty())
        throw EvidenceError(kExitRefused, "entry.refused." + e.refused, what + ": " + e.refused + " " + e.path);
    c.path = e.path;
    c.exit = e.exit;
    c.env = e.envelope;
    return c;
}

std::set<std::string> catalogIds(const Call& c) {
    std::set<std::string> ids;
    if (!c.env || c.timeout() || c.code() != 0) return ids;
    const Json& res = needObject(*c.env, "result", "", c.path);
    for (const auto& cmd : needArray(res, "commands", "result", c.path).asArray()) {
        const Json& id = need(cmd, "id", "result.commands[]", c.path);
        if (id.isString()) ids.insert(id.asString());
    }
    return ids;
}

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

std::vector<std::int64_t> intList(const Json& a) {
    std::vector<std::int64_t> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(x.asInt());
    return v;
}

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Json num(const Json& x) {
    if (x.isInt()) return x;
    if (x.isNumber() && std::isfinite(x.asDouble())) return x;
    return Json();
}

bool truthy(const Json& x) {
    if (x.isNull()) return false;
    if (x.isBool()) return x.asBool();
    if (x.isInt()) return x.asInt() != 0;
    if (x.isNumber()) return x.asDouble() != 0.0;
    if (x.isString()) return !x.asString().empty();
    return x.size() > 0;
}

std::string fixed(double x, int digits) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", digits, x);
    return buf;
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

std::string pyStr(const Json& v) {
    if (v.isNull()) return "None";
    if (v.isBool()) return v.asBool() ? "True" : "False";
    if (v.isInt()) return std::to_string(v.asInt());
    if (v.isNumber()) return mg::xstats::pyRepr(v.asDouble());
    if (v.isString()) return v.asString();
    return v.dump();
}

Json numOrNull(double x) { return std::isnan(x) ? Json() : Json(x); }

}  // namespace mgevidence::entries::m6
