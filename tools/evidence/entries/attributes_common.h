// Shared rules of the E57 and E63 entry analyses (Round 7 M2, MG-936): the old E63 script imported them from E57's
// script (`realised`, `judge`-style tolerances, `key_miss`, `derangement`, NEUTRAL); here one header serves both C++
// files. key_met is the MG-923 port (mg::analysis::attributeKeyMet), the rest is ported literally from
// scripts/experiments/e57/analysis.py and e63/analysis.py at the oracle revision 1395999ce.
#pragma once

#include "entry.h"

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::entries::attr {

using mg::Json;

// Python truthiness of a parsed JSON value.
inline bool truthy(const Json& v) {
    switch (v.type()) {
    case Json::Type::Null: return false;
    case Json::Type::Bool: return v.asBool();
    case Json::Type::Int: return v.asInt() != 0;
    case Json::Type::Double: return v.asDouble() != 0.0;
    case Json::Type::String: return !v.asString().empty();
    default: return v.size() > 0;
    }
}

// x.get(k) of a dict (null for a missing key or a non-object).
inline Json get(const Json& o, const char* k) { return o.isObject() && o.contains(k) ? o[k] : Json(); }

// float(x) as the old `try: float(x) except (TypeError, ValueError)`: nullopt where Python raises.
inline std::optional<double> pyFloatOf(const Json& v) {
    if (v.isBool()) return v.asBool() ? 1.0 : 0.0;
    if (v.isInt()) return static_cast<double>(v.asInt());
    if (v.type() == Json::Type::Double) return v.asDouble();
    if (!v.isString()) return std::nullopt;
    std::string t = v.asString();
    const auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; };
    while (!t.empty() && ws(t.front())) t.erase(t.begin());
    while (!t.empty() && ws(t.back())) t.pop_back();
    if (t.empty()) return std::nullopt;
    try {
        std::size_t used = 0;
        const double d = std::stod(t, &used);
        if (used == t.size()) return d;
    } catch (...) {
    }
    return std::nullopt;
}

// Python `==` of two JSON values (numbers by value, bool as int).
inline bool pyEq(const Json& a, const Json& b) {
    if ((a.isNumber() || a.isBool()) && (b.isNumber() || b.isBool())) {
        const double x = a.isBool() ? (a.asBool() ? 1.0 : 0.0) : a.asDouble();
        const double y = b.isBool() ? (b.asBool() ? 1.0 : 0.0) : b.asDouble();
        return x == y;
    }
    return a == b;
}

// corpus.key_met (MG-923 port): true / false / nullopt; a script raise is a technical analysis error.
inline std::optional<bool> keyMet(const Json& realisedKey, const Json& attrs) {
    auto r = mg::analysis::attributeKeyMet(realisedKey, attrs);
    if (!r) throw EvidenceError(kExitInternal, "entry.internal.key_met", r.error().code + ": " + r.error().message);
    return r.value();
}
inline bool keyMetTrue(const Json& realisedKey, const Json& attrs) {
    const auto k = keyMet(realisedKey, attrs);
    return k && *k;
}

// The status of one recorded studio call as the old scripts classify it: `crashed` (code None, code 1, or a non-zero
// code without an envelope), `refused` (another non-zero code), or ok. A refused recorded read (MG-909) is a
// technical failure: the unit is excluded and the attempt listed.
struct Call {
    std::string status;  // ok | crashed | refused | recorded
    Json exit;           // int or "timeout"
    std::optional<Json> envelope;
    std::string path, refusedReason;
};

inline Call readCall(const RecordedInputs& rec, const Json& callNo) {
    Call c;
    if (!callNo.isInt()) {
        c.status = "recorded";
        c.refusedReason = "recorded.unlisted";
        c.path = "recorded/call-unknown.json";
        return c;
    }
    const auto e = rec.envelopeOfCall(callNo.asInt());
    c.path = e.path;
    if (!e.refused.empty()) {
        c.status = "recorded";
        c.refusedReason = e.refused;
        return c;
    }
    c.envelope = e.envelope;
    c.exit = e.exit;
    if (!e.exit.isInt() || e.exit.asInt() == 1 || (e.exit.asInt() != 0 && !e.envelope)) c.status = "crashed";
    else c.status = e.exit.asInt() != 0 ? "refused" : "ok";
    return c;
}

// "timeout" / "crash exit N" of a crashed call (the old `"timeout" if code is None else f"crash exit {code}"`).
inline std::string crashReason(const Call& c) {
    return c.exit.isInt() ? "crash exit " + std::to_string(c.exit.asInt()) : std::string("timeout");
}

// The `result` object of an exit-0 call (required: an exit-0 call without an envelope is a missing key).
inline const Json& resultOf(const Call& c, const std::string& what) {
    if (!c.envelope)
        throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                            "required key result missing in " + c.path + " (" + what + ": exit 0 without an envelope)");
    return needObject(*c.envelope, "result", "", c.path);
}

// e57 `realised` on an exit-0 adherence call: {key, tempo (float or null), metre}. Required keys (emitter
// src/analysis/adherence/adherence_instrument.cpp:423 realised_key, :390-401 score_vs_plan.tempo/metre via fieldJson/notGiven, both
// always carrying `actual`): result.realised_key.key, result.score_vs_plan.tempo.actual, result.score_vs_plan.metre.actual.
inline Json realisedOf(const Call& c) {
    const Json& res = resultOf(c, "adherence");
    const Json& rk = needObject(res, "realised_key", "result", c.path);
    const Json& svp = needObject(res, "score_vs_plan", "result", c.path);
    const Json& tempo = need(needObject(svp, "tempo", "result.score_vs_plan", c.path), "actual", "result.score_vs_plan.tempo", c.path);
    const Json& metre = need(needObject(svp, "metre", "result.score_vs_plan", c.path), "actual", "result.score_vs_plan.metre", c.path);
    Json r = Json::object();
    r["key"] = need(rk, "key", "result.realised_key", c.path);
    const auto t = pyFloatOf(tempo);
    r["tempo"] = t ? Json(*t) : Json();
    r["metre"] = metre;
    return r;
}

// abs(real tempo - float(stated)) <= 0.5 (R6-007); a stated tempo that is not a number raised in the old scripts.
inline bool tempoMet(const Json& real, const Json& statedValue) {
    if (!real["tempo"].isNumber()) return false;
    const auto v = pyFloatOf(statedValue);
    if (!v) throw EvidenceError(kExitInternal, "entry.internal.tempo", "a stated tempo is not a number");
    return std::fabs(real["tempo"].asDouble() - *v) <= 0.5;
}

// `share` / `score`: met over stated (bools), None (nullopt) when nothing is stated.
inline std::optional<double> shareOf(const Json& verdicts, const std::vector<std::string>& order) {
    std::int64_t met = 0, stated = 0;
    for (const auto& k : order) {
        const Json& v = verdicts[k];
        if (v.isNull()) continue;
        ++stated;
        met += v.asBool() ? 1 : 0;
    }
    if (!stated) return std::nullopt;
    return static_cast<double>(met) / static_cast<double>(stated);
}
inline Json opt(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

// e57 `key_miss(attrs, real)`: hyphenated_accidental, bare_tonic, mode, other.
inline std::string keyMiss(const Json& attrs, const Json& real) {
    const Json& t = attrs["key_tonic"];
    if (!t.isObject()) throw EvidenceError(kExitInternal, "entry.internal.key_miss", "key_miss without a stated tonic");
    const std::string v = t["value"].asString();
    if (v.find('#') != std::string::npos || (v.size() > 1 && v.substr(1).find('b') != std::string::npos))
        return "hyphenated_accidental";
    if (!truthy(get(attrs, "mode"))) return "bare_tonic";
    Json a = Json::object();
    a["key_tonic"] = t;
    a["mode"] = Json();
    const Json key = real.isObject() && real.size() > 0 ? real["key"] : Json();
    if (keyMetTrue(key, a)) return "mode";
    return "other";
}

// e57 `derangement(ids)`: Sattolo over random.Random(seed) with randrange(i) from the end; {id: partner}.
inline Json derangement(const std::vector<std::string>& ids, std::uint64_t seed) {
    std::vector<std::string> order = ids;
    mg::xstats::PyRandom rng(seed);
    for (std::size_t i = order.size() - 1; order.size() > 1 && i > 0; --i) {
        const auto j = static_cast<std::size_t>(rng.randrange(0, i));
        std::swap(order[i], order[j]);
    }
    Json m = Json::object();
    for (std::size_t i = 0; i < ids.size(); ++i) m[ids[i]] = Json(order[i]);
    return m;
}

inline std::vector<double> numbers(const Json& a) {
    std::vector<double> v;
    for (const auto& x : a.asArray()) v.push_back(x.asDouble());
    return v;
}

}  // namespace mgevidence::entries::attr
