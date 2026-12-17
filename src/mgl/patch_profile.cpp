// MG-3618 (F11): patch-profile check. The rules and their order follow patch_profile in
// scripts/experiments/review/chart_review.py (457a298ad), so the refusal reasons are unchanged.
#include "midigenesis/mgl/patch_profile.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::chart {

namespace {

struct Refusal {
    const char* reason;
};

void require(bool ok, const char* reason) {
    if (!ok) throw Refusal{reason};
}

// A finite number; booleans are their own JSON type, so `true` is not a number here (Python: type in (float, int)).
double number(const Json* v) {
    require(v != nullptr && v->isNumber() && std::isfinite(v->asDouble()), "missing or invalid measurement");
    return v->asDouble();
}

const Json* field(const JsonObject& o, std::string_view key) {
    const auto it = o.find(key);
    return it == o.end() ? nullptr : &it->second;
}

bool isByte(const Json& v, std::int64_t low = 0) {
    return v.isInt() && v.asInt() >= low && v.asInt() <= 127;
}

bool nonEmptyString(const Json* v) { return v != nullptr && v->isString() && !v->asString().empty(); }

bool blank(const std::string& s) {
    for (const unsigned char c : s)
        if (!std::isspace(c)) return false;
    return true;
}

std::set<std::string> keysOf(const JsonObject& o) {
    std::set<std::string> out;
    for (const auto& [k, v] : o) out.insert(k);
    return out;
}

// profile.get(name, []) for a field the caller then requires to be a list.
const Json* listOr(const JsonObject& o, std::string_view key, const Json& empty) {
    const Json* v = field(o, key);
    return v ? v : &empty;
}

bool truthyList(const Json* v) { return v != nullptr && v->isArray() && !v->asArray().empty(); }

void check(const JsonObject& p, std::string_view dialect, std::string_view lane) {
    static const std::set<std::string> kFields = {"dialect", "lane", "patch", "blocked_keys", "allowed_keys",
                                                  "velocity_bands", "floor_db", "calibration", "responses",
                                                  "zero_gain_mutes"};
    for (const auto& [k, v] : p) require(kFields.count(k) != 0, "invalid patch profile");
    const Json* d = field(p, "dialect");
    const Json* l = field(p, "lane");
    require(d && d->isString() && d->asString() == dialect && l && l->isString() && l->asString() == lane,
            "patch profile does not match dialect and edited lane");
    const Json* patch = field(p, "patch");
    require(patch && patch->isString() && !blank(patch->asString()), "missing patch name");
    const Json emptyList{JsonArray{}};
    std::set<std::int64_t> blocked, allowed;
    for (const char* name : {"blocked_keys", "allowed_keys"}) {
        const Json* keys = listOr(p, name, emptyList);
        require(keys->isArray(), "invalid patch key list");
        auto& seen = std::string_view(name) == "blocked_keys" ? blocked : allowed;
        for (const auto& k : keys->asArray()) {
            require(isByte(k), "invalid patch key list");
            require(seen.insert(k.asInt()).second, "invalid patch key list");
        }
    }
    const Json* allowedKeys = field(p, "allowed_keys");
    require(allowedKeys == nullptr || truthyList(allowedKeys), "empty allowed_keys");
    if (const Json* cal = field(p, "calibration")) {
        bool ok = cal->isObject();
        if (ok) {
            const auto& c = cal->asObject();
            for (const char* k : {"kit", "plugin_state", "articulation", "id", "date"}) ok = ok && nonEmptyString(field(c, k));
            const Json* offset = field(c, "offset");
            ok = ok && offset && offset->isInt() && offset->asInt() >= -127 && offset->asInt() <= 127;
        }
        require(ok, "invalid patch calibration");
        number(field(cal->asObject(), "gain_db"));  // a missing gain_db is a missing measurement (Python: KeyError)
    }
    const Json* bands = listOr(p, "velocity_bands", emptyList);
    const Json* responses = listOr(p, "responses", emptyList);
    const Json* mutes = field(p, "zero_gain_mutes");
    require((mutes == nullptr || mutes->isBool()) && responses->isArray(), "invalid response profile");
    const bool probes = truthyList(bands) || truthyList(responses);
    require(bands->isArray() && probes == (field(p, "floor_db") != nullptr), "probes need floor_db");
    if (truthyList(responses)) {
        require(field(p, "calibration") != nullptr && !truthyList(bands), "use calibrated responses or velocity bands");
        static const std::set<std::string> kProbe = {"db", "id", "key", "when"};
        static const std::set<std::string> kWhen = {"velocity", "duration", "cc7", "cc11", "bend", "release_ms"};
        std::set<std::string> names;
        for (const auto& r : responses->asArray()) {
            bool ok = r.isObject() && keysOf(r.asObject()) == kProbe;
            if (ok) {
                const auto& o = r.asObject();
                const Json* id = field(o, "id");
                ok = isByte(*field(o, "key")) && nonEmptyString(id) && names.count(id->asString()) == 0;
            }
            require(ok, "invalid probe");
            const auto& o = r.asObject();
            names.insert(field(o, "id")->asString());
            number(field(o, "db"));
            const Json* when = field(o, "when");
            bool fields = when->isObject() && field(when->asObject(), "velocity") != nullptr;
            if (fields)
                for (const auto& [k, v] : when->asObject()) fields = fields && kWhen.count(k) != 0;
            require(fields, "invalid probe fields");
            for (const auto& [k, pair] : when->asObject()) {
                require(pair.isArray() && pair.asArray().size() == 2, "invalid probe interval");
                const double low = number(&pair.asArray()[0]);
                const double high = number(&pair.asArray()[1]);
                require(low <= high, "invalid probe interval");
            }
        }
    }
    if (probes) number(field(p, "floor_db"));
    std::map<std::int64_t, std::vector<std::pair<std::int64_t, std::int64_t>>> seen;
    static const std::set<std::string> kBand = {"db", "high", "key", "low"};
    for (const auto& band : bands->asArray()) {
        require(band.isObject() && keysOf(band.asObject()) == kBand, "invalid velocity band");
        const auto& b = band.asObject();
        const Json& key = *field(b, "key");
        const Json& lo = *field(b, "low");
        const Json& hi = *field(b, "high");
        require(key.isInt() && lo.isInt() && hi.isInt() && isByte(key) && lo.asInt() >= 1 && lo.asInt() <= hi.asInt() &&
                    hi.asInt() <= 127,
                "invalid key or velocity");
        number(field(b, "db"));
        auto& spans = seen[key.asInt()];
        for (const auto& [a, z] : spans) require(!(lo.asInt() <= z && hi.asInt() >= a), "overlapping velocity bands");
        spans.emplace_back(lo.asInt(), hi.asInt());
    }
    require(truthyList(field(p, "blocked_keys")) || truthyList(allowedKeys) || probes, "empty patch profile");
    for (const auto k : blocked) require(allowed.count(k) == 0, "conflicting patch keys");
}

}  // namespace

Result<std::string> checkPatchProfile(std::string_view bytes, std::string_view dialect, std::string_view lane) {
    const auto refuse = [](const char* reason) { return Result<std::string>::fail("patch_profile.refused", reason); };
    if (bytes.empty() || bytes.size() > kMaxPatchProfileBytes) return refuse("empty or oversized input");
    const auto parsed = Json::parse(bytes);
    if (!parsed) return refuse(parsed.error().code == "json.duplicate_key" ? "duplicate JSON field" : "invalid patch profile JSON");
    if (!parsed.value().isObject()) return refuse("invalid patch profile");
    try {
        check(parsed.value().asObject(), dialect, lane);
    } catch (const Refusal& r) {
        return refuse(r.reason);
    }
    return sha256Hex(std::string(bytes));
}

}  // namespace mg::chart
