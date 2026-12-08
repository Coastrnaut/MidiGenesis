// Round 7 M4 entry helpers (m4common.h).
#include "m4common.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <cstdio>

namespace mgevidence::entries::m4 {

using mg::Json;

void Reader::exclude(const std::string& unit, const std::string& reason) const {
    Json e = Json::object();
    e["unit"] = Json(unit);
    e["reason"] = Json(reason);
    out.exclusions.push(e);
}

Call Reader::call(const Json& number) const {
    Call c;
    if (!number.isInt()) {
        c.path = "recorded/call-unknown.json";
        c.refused = "recorded.unlisted";
        out.technicalFailures.push(technicalFailure(c.path, c.refused));
        return c;
    }
    const auto e = in.recorded->envelopeOfCall(number.asInt());
    c.path = e.path;
    if (!e.refused.empty()) {
        c.refused = e.refused;
        out.technicalFailures.push(technicalFailure(e.path, e.refused));
        return c;
    }
    c.timeout = !e.exit.isInt();
    c.code = e.exit.isInt() ? e.exit.asInt() : 0;
    if (e.envelope && e.envelope->isObject()) c.env = e.envelope;
    else if (e.envelope) c.env = e.envelope;  // a non-object envelope is kept; key reads then fail as missing keys
    return c;
}

const Json& Reader::result(const Call& c, const std::string& what) const {
    if (!c.env)
        throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                            "required key result missing in " + c.path + " (" + what + ": exit 0 without an envelope)");
    return needObject(*c.env, "result", "", c.path);
}

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> out;
    for (const auto& x : a.asArray()) out.push_back(x.asString());
    return out;
}

std::string fixed(double x, int digits) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", digits, x);
    return buf;
}

std::string pyStr(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "None";
        case Json::Type::Bool: return v.asBool() ? "True" : "False";
        case Json::Type::Int: return std::to_string(v.asInt());
        case Json::Type::Double: return mg::xstats::pyRepr(v.asDouble());
        case Json::Type::String: return v.asString();
        default: return v.dump();
    }
}

std::string pyReprStr(const std::string& s) {
    const bool dq = s.find('\'') != std::string::npos && s.find('"') == std::string::npos;
    const char q = dq ? '"' : '\'';
    std::string out(1, q);
    for (unsigned char ch : s) {
        if (ch == 0x5c) out += "\\\\";
        else if (ch == static_cast<unsigned char>(q)) out += std::string("\\") + q;
        else if (ch == 0x0a) out += "\\n";
        else if (ch == 0x0d) out += "\\r";
        else if (ch == 0x09) out += "\\t";
        else if (ch < 0x20 || ch == 0x7f) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            out += buf;
        } else out += static_cast<char>(ch);
    }
    return out + q;
}

Json pyAdd(const Json& a, const Json& b) {
    if (a.isInt() && b.isInt()) return Json(a.asInt() + b.asInt());
    return Json(a.asDouble() + b.asDouble());
}

bool pyLess(const Json& a, const Json& b) {
    if (a.isInt() && b.isInt()) return a.asInt() < b.asInt();
    return a.asDouble() < b.asDouble();
}

}  // namespace mgevidence::entries::m4
