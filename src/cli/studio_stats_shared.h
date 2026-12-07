#pragma once
// MG-898..MG-905: input helpers shared by the `studio stats` command files (studio_stats.cpp and the MG-903..MG-905
// studio_stats_<name>.cpp files). Qt-free.
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::studio::stats_shared {

inline Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

inline Result<Json> usage(const std::string& message) { return Result<Json>::fail("studio.usage.params", message); }

// --data FILE: a JSON object whose keys fill the params not given inline; a key given in both is refused.
inline Result<Json> mergeData(const Json& given) {
    Json p = given.isObject() ? given : Json::object();
    if (!p.contains("data")) return p;
    if (!p["data"].isString()) return usage("data must be a file path");
    const std::string path = p["data"].asString();
    std::ifstream in(path, std::ios::binary);
    if (!in) return Result<Json>::fail("studio.usage.data", "cannot read the data file " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto doc = Json::parse(ss.str());
    if (!doc.ok() || !doc.value().isObject()) return Result<Json>::fail("studio.usage.data", "the data file must hold one JSON object");
    Json out = Json::object();
    for (const auto& [k, v] : p.asObject())
        if (k != "data") out[k] = v;
    for (const auto& [k, v] : doc.value().asObject()) {
        if (k == "data" || out.contains(k)) return usage("'" + k + "' is given both inline and in the data file");
        out[k] = v;
    }
    return out;
}

inline std::vector<double> numbersOf(const Json& a) {
    std::vector<double> v;
    for (const auto& x : a.asArray()) v.push_back(xstats::isPyNumber(x) ? xstats::pyNumber(x) : std::nan(""));
    return v;
}

inline bool isIntIn(const Json& v, std::int64_t lo) { return v.isInt() && v.asInt() >= lo; }
inline bool isUnit(const Json& v) { return v.isNumber() && v.asDouble() > 0.0 && v.asDouble() < 1.0; }
inline bool isFiniteNumber(const Json& v) { return v.isNumber() && std::isfinite(v.asDouble()); }

// Registered constant given another value: {"NAME": {"registered": r, "given": g}} (MG-898 FR-011, research B1).
inline void noteOverride(Json& overrides, const char* name, std::int64_t registered, const Json& given) {
    if (given.isNull() || given.asInt() == registered) return;
    Json o = Json::object();
    o["registered"] = registered;
    o["given"] = given;
    overrides[name] = o;
}

// Reads a whole file as bytes; false when it cannot be opened.
inline bool readFileBytes(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

}  // namespace mg::studio::stats_shared
