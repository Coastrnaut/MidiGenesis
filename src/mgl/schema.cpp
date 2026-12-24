// MGL JSON Schema generation and subset validation (MG-163). The field table below mirrors the closed loader in ast_json.cpp
// (contract §3 and §9.1-§9.5); tests prove agreement over every fixture, a maximal plan and a pattern corpus.
#include "midigenesis/mgl/schema.h"

#include "midigenesis/mgl/ast.h"

#include <deque>
#include <map>
#include <optional>
#include <regex>
#include <set>

namespace mg::mgl {

namespace {

Json obj(JsonObject o) { return Json(std::move(o)); }
Json arr(JsonArray a) { return Json(std::move(a)); }
Json ref(const char* def) { return Json(std::string("#/$defs/") + def); }
Json refObj(const char* def) { return obj({{"$ref", ref(def)}}); }
Json strings(std::initializer_list<const char*> values) {
    JsonArray a;
    for (const char* v : values) a.emplace_back(v);
    return arr(std::move(a));
}
Json enumOf(std::initializer_list<const char*> values) { return obj({{"type", "string"}, {"enum", strings(values)}}); }
Json pattern(const char* p) { return obj({{"type", "string"}, {"pattern", p}}); }
Json arrayOf(Json items, bool nonEmpty) {
    JsonObject o{{"type", "array"}, {"items", std::move(items)}};
    if (nonEmpty) o["minItems"] = Json(1);
    return obj(std::move(o));
}
// Closed object: properties, required names.
Json closed(JsonObject props, std::initializer_list<const char*> required) {
    JsonObject o{{"type", "object"}, {"additionalProperties", false}, {"properties", obj(std::move(props))}};
    if (required.size() > 0) o["required"] = strings(required);
    return obj(std::move(o));
}

constexpr const char* kNumeral = "(?:VII|vii|III|iii|VI|vi|IV|iv|II|ii|V|v|I|i)";

Json buildSchema() {
    const Json number = obj({{"type", "number"}});
    JsonObject defs;
    defs["int32"] = obj({{"type", "integer"}, {"minimum", Json(std::int64_t(-2147483648LL))}, {"maximum", Json(std::int64_t(2147483647LL))}});
    defs["identifier"] = obj({{"type", "string"}, {"pattern", "^[A-Za-z_][A-Za-z0-9_]*$"}, {"minLength", 1}, {"maxLength", 64}});
    defs["enumWord"] = obj({{"type", "string"}, {"pattern", "^[a-z_][a-z0-9_]*$"}, {"minLength", 1}, {"maxLength", 64}});
    defs["pitch"] = pattern("^[A-G](?:#{1,2}|b{1,2})?(?:-1|[0-9])$");
    defs["pitchClass"] = pattern("^[A-G][#b]?$");
    defs["motifItem"] = pattern("^(?:r|[A-G](?:#{1,2}|b{1,2})?(?:-1|[0-9]))$");
    defs["chord"] = obj({{"type", "string"}, {"maxLength", 32},
                         {"pattern", std::string("^(?:[A-G][#b]?[A-Za-z0-9#+()]*(?:/[A-G][#b]?)?|[b#]?") + kNumeral + "[A-Za-z0-9+]*(?:/" + kNumeral + ")?)$"},
                         {"description", "chord symbol (root, suffix, optional /bass) or roman numeral (MG-152)"}});
    defs["duration"] = obj({{"type", "string"}, {"pattern", "^(?=[0-9]{1,7}/)0*[1-9][0-9]*/(?=[0-9]{1,7}(?:[.t]|$))0*[1-9][0-9]*\\.{0,2}(?:t(?:[0-9]{1,7}(?::[0-9]{1,7})?)?)?$"},
                            {"description", "N/D with up to two dots and an optional tuplet t[A[:N]]; terms 1..65536, reduced D a power of two (loader rule)"}});
    defs["beat"] = obj({{"type", "string"}, {"pattern", "^(?=[0-9]{1,7}(?:/|$))0*[1-9][0-9]*(?:/(?=[0-9]{1,7}$)0*[1-9][0-9]*)?$"}, {"description", "positive N or N/D"}});
    defs["position"] = closed({{"bar", refObj("int32")}, {"beat", refObj("beat")}}, {"bar"});
    defs["key"] = closed({{"tonic", refObj("pitchClass")}, {"mode", refObj("enumWord")}}, {"mode", "tonic"});
    defs["tempo"] = closed({{"bpm", number}, {"at", refObj("position")}}, {"bpm"});
    defs["meter"] = closed({{"numerator", refObj("int32")}, {"denominator", refObj("int32")}, {"bar", refObj("int32")}}, {"denominator", "numerator"});
    defs["section"] = closed({{"name", refObj("identifier")}, {"bars", refObj("int32")}, {"type", refObj("enumWord")}, {"energy", number},
                              {"energy_to", number}, {"tension", number}, {"harmony", refObj("identifier")}, {"velocity", refObj("int32")},
                              {"velocity_to", refObj("int32")},
                              {"levels", arrayOf(closed({{"from", refObj("int32")}, {"to", refObj("int32")}, {"intensity", number}, {"polyphony", refObj("int32")}},
                                                         {"from", "to"}), true)}, {"ending", enumOf({"hit", "fade"})}, {"ending_beat", refObj("beat")}, {"ending_bars", refObj("int32")}},
                             {"bars", "name"});
    defs["harmonyBar"] = obj({{"oneOf", arr({arrayOf(refObj("chord"), true),
                                             closed({{"repeat", refObj("int32")}, {"bars", arrayOf(refObj("harmonyBar"), true)}}, {"bars", "repeat"})})},
                              {"description", "one bar of chords, or a repeat group {repeat, bars}"}});
    defs["cadence"] = closed({{"type", enumOf({"authentic", "half", "plagal", "deceptive"})}, {"bar", refObj("int32")}}, {"type"});
    defs["modulation"] = closed({{"key", refObj("key")}, {"bar", refObj("int32")}}, {"bar", "key"});
    defs["lock"] = closed({{"from", refObj("int32")}, {"to", refObj("int32")}}, {"from", "to"});
    defs["harmony"] = closed({{"name", refObj("identifier")}, {"bars", arrayOf(refObj("harmonyBar"), true)},
                              {"voicing", enumOf({"close", "open", "drop2", "drop3", "spread"})},
                              {"cadences", arrayOf(refObj("cadence"), true)}, {"modulations", arrayOf(refObj("modulation"), true)},
                              {"locks", arrayOf(refObj("lock"), true)}},
                             {"bars", "name"});
    defs["transform"] = closed({{"op", enumOf({"transpose", "invert", "retrograde", "augment", "diminish", "fragment", "diatonic"})},
                                {"semitones", refObj("int32")}, {"axis", refObj("pitch")}, {"factor", refObj("beat")},
                                {"from", refObj("int32")}, {"to", refObj("int32")}, {"steps", refObj("int32")}},
                               {"op"});
    defs["intervals"] = closed({{"start", refObj("pitch")},
                                {"steps", arrayOf(obj({{"oneOf", arr({obj({{"type", "integer"}, {"minimum", -127}, {"maximum", 127}}),
                                                                      obj({{"const", "r"}})})}}),
                                                  true)}},
                               {"start", "steps"});
    defs["theme"] = closed({{"name", refObj("identifier")}, {"from", refObj("identifier")}, {"motif", arrayOf(refObj("motifItem"), true)},
                            {"rhythm", arrayOf(refObj("duration"), true)},
                            {"development", enumOf({"none", "sequential", "inversion", "retrograde", "retrograde_inversion", "augmentation",
                                                    "diminution", "fragmentation"})},
                            {"intervals", refObj("intervals")}, {"transforms", arrayOf(refObj("transform"), true)},
                            {"meter", closed({{"numerator", refObj("int32")}, {"denominator", refObj("int32")}}, {"denominator", "numerator"})},
                            {"pickup", refObj("duration")}},
                           {"name"});
    defs["phraseItem"] = obj({{"oneOf", arr({closed({{"ref", refObj("identifier")}, {"transforms", arrayOf(refObj("transform"), true)}}, {"ref"}),
                                             closed({{"rest", refObj("duration")}}, {"rest"})})}});
    defs["phrase"] = closed({{"name", refObj("identifier")}, {"items", arrayOf(refObj("phraseItem"), true)}}, {"items", "name"});
    defs["follow"] = closed({{"kind", enumOf({"harmony", "track"})}, {"mode", enumOf({"snap", "transpose", "relative"})}, {"target", refObj("identifier")}}, {"kind", "target"});
    defs["register"] = closed({{"low", refObj("pitch")}, {"high", refObj("pitch")}}, {"high", "low"});
    defs["params"] = obj({{"type", "object"}, {"propertyNames", refObj("identifier")}, {"additionalProperties", number}});
    defs["override"] = closed({{"section", refObj("identifier")}, {"engine", refObj("identifier")}, {"density", number},
                               {"params", refObj("params")}, {"variation", number}, {"mute", obj({{"const", true}})}, {"theme", refObj("identifier")},
                               {"theme_transforms", arrayOf(refObj("transform"), true)},  // MG-2370: only with theme (reader)
                               {"controllers", arrayOf(closed({{"controller", refObj("int32")}, {"from", refObj("int32")}, {"to", refObj("int32")}},
                                                              {"controller", "from"}), true)},
                               {"anchors", arrayOf(closed({{"pitch", refObj("pitch")}, {"at", refObj("position")}, {"length", refObj("duration")}, {"velocity", refObj("int32")}},
                                                          {"at", "length", "pitch"}), true)}},
                              {"section"});
    defs["track"] = closed({{"name", refObj("identifier")}, {"instrument", refObj("identifier")}, {"density", number},
                            {"overrides", arrayOf(refObj("override"), true)}, {"engine", refObj("identifier")}, {"role", refObj("enumWord")},
                            {"follow", refObj("follow")}, {"register", refObj("register")}, {"theme", refObj("identifier")},
                            {"variation", number}, {"params", refObj("params")}, {"sections", arrayOf(refObj("identifier"), true)},
                            {"channel", refObj("int32")}, {"program", refObj("int32")}, {"max_leap", refObj("int32")}, {"key_change", enumOf({"follow", "keep"})},
                            {"drum_map", arrayOf(obj({{"type", "integer"}, {"minimum", 0}, {"maximum", 127}}), true)}},
                           {"name"});
    defs["patchOp"] = closed({{"op", enumOf({"clear", "note", "velocity", "articulation", "cc", "bend", "pressure"})},
                              {"target", enumOf({"notes", "controls", "all"})}, {"pitch", refObj("pitch")}, {"at", refObj("position")},
                              {"length", refObj("duration")}, {"velocity", refObj("int32")},
                              {"articulation", enumOf({"normal", "staccato", "legato", "accent", "tenuto", "marcato"})},
                              {"controller", refObj("int32")}, {"value", refObj("int32")}},
                             {"op"});
    defs["patch"] = closed({{"track", refObj("identifier")}, {"from", refObj("int32")}, {"to", refObj("int32")},
                            {"ops", arrayOf(refObj("patchOp"), true)}},
                           {"from", "ops", "to", "track"});

    JsonObject props{
        {"mgl_version", obj({{"type", "integer"}, {"const", kMglVersion}})},
        {"title", obj({{"type", "string"}, {"minLength", 1}, {"maxLength", 256}})},
        {"genre", refObj("enumWord")},
        {"style", refObj("enumWord")},  // MG-1959
        {"channels", enumOf({"repeat"})},
        {"arrange", enumOf({"energy"})},
        {"cue_seconds", obj({{"type", "number"}, {"minimum", 0.001}, {"maximum", 3600}})},  // MG-2339: above 0, at most 3 decimals
        {"ppq", refObj("int32")},
        {"pickup", refObj("duration")},
        {"key", refObj("key")},
        {"scale", refObj("enumWord")},
        {"tuning", closed({{"name", refObj("enumWord")}, {"cents", arrayOf(number, true)}}, {"cents", "name"})},  // MG-1424
        {"tempos", arrayOf(refObj("tempo"), false)},
        {"meters", arrayOf(refObj("meter"), false)},
        {"sections", arrayOf(refObj("section"), false)},
        {"harmonies", arrayOf(refObj("harmony"), false)},
        {"themes", arrayOf(refObj("theme"), false)},
        {"phrases", arrayOf(refObj("phrase"), false)},
        {"tracks", arrayOf(refObj("track"), false)},
        {"patches", arrayOf(refObj("patch"), false)},
    };
    JsonObject root{
        {"$schema", "https://json-schema.org/draft/2020-12/schema"},
        {"$id", kMglSchemaId},
        {"title", "MGL plan, version 1"},
        {"x-mgl-schema-revision", kMglSchemaRevision},
        {"description",
         "MidiGenesis Music Genesis Language (MGL) version 1 JSON plan. Structural schema generated from the closed loader "
         "(contract mgl-ast-v1.md sections 3 and 9); necessary, not sufficient. Not expressed here and checked by the loader or "
         "semantic validation: numeric ranges (tempo, PPQ, bars, channel 1..16, program 0..127, velocity, energy), duration terms "
         "1..65536 with a reduced denominator that is a power of two, the title limit of 256 UTF-8 bytes (the schema counts code "
         "points), references between names, theme and phrase cycles, engine parameter contracts, and keys, scales, chords, "
         "roles and instruments known to the theory library. Optional fields are omitted, never null."},
        {"type", "object"},
        {"additionalProperties", false},
        {"required", strings({"mgl_version"})},
        {"properties", obj(std::move(props))},
        {"$defs", obj(std::move(defs))},
    };
    return obj(std::move(root));
}

// ---------------- validator ----------------

std::string escapePointer(const std::string& k) {
    std::string out;
    for (char c : k) {
        if (c == '~') out += "~0";
        else if (c == '/') out += "~1";
        else out += c;
    }
    return out;
}

// MG-2695: the offending JSON value for a message: its JSON text, at most 64 bytes (cut on a code point), then "...".
std::string valueText(const Json& v) {
    std::string t = v.dump();
    if (t.size() <= 64) return t;
    std::size_t end = 64;
    while (end > 0 && (static_cast<unsigned char>(t[end]) & 0xC0) == 0x80) --end;
    return t.substr(0, end) + "...";
}

std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
}

bool typeMatches(const std::string& t, const Json& v) {
    if (t == "object") return v.isObject();
    if (t == "array") return v.isArray();
    if (t == "string") return v.isString();
    if (t == "integer") return v.isInt();
    if (t == "number") return v.isNumber();
    if (t == "boolean") return v.isBool();
    if (t == "null") return v.isNull();
    return false;
}

// MG-1032 (FR-007): the retained data-supplied `pattern` regex is bounded. Patterns over 256 bytes, with a back-reference or
// with a repeated group that can repeat without consuming a required atom are refused before compiling; checked values are
// at most 4,096 bytes; the per-thread compiled cache keeps at most 64 patterns (the oldest is dropped).
constexpr std::size_t kMaxPatternBytes = 256;
constexpr std::size_t kMaxPatternValueBytes = 4096;
constexpr std::size_t kMaxCachedPatterns = 64;

// 0: no quantifier at i; 1: bounded (?, {n}, {n,m}); 2: unbounded (*, +, {n,}). Advances i past it and a lazy '?'.
int quantifierAt(const std::string& p, std::size_t& i) {
    if (i >= p.size()) return 0;
    int q = 0;
    if (p[i] == '*' || p[i] == '+') { q = 2; ++i; }
    else if (p[i] == '?') { q = 1; ++i; }
    else if (p[i] == '{') {
        std::size_t j = i + 1, digits = 0;
        while (j < p.size() && p[j] >= '0' && p[j] <= '9') { ++j; ++digits; }
        if (digits == 0) return 0;
        bool open = false;
        if (j < p.size() && p[j] == ',') {
            ++j;
            std::size_t more = 0;
            while (j < p.size() && p[j] >= '0' && p[j] <= '9') { ++j; ++more; }
            open = more == 0;
        }
        if (j >= p.size() || p[j] != '}') return 0;  // a literal brace
        q = open ? 2 : 1;
        i = j + 1;
    }
    if (q && i < p.size() && p[i] == '?') ++i;
    return q;
}

// Scans the alternatives from i up to the matching ')' (or the end). Returns true when some alternative has at least one
// atom and every top-level atom of it carries a quantifier. Sets *risky for an unbounded group of that kind and *backRef for
// \1..\9 or \k< outside a class.
bool scanAlternatives(const std::string& p, std::size_t& i, bool* risky, bool* backRef) {
    bool anyAllQuantified = false, allQuantified = true;
    int atoms = 0;
    while (i < p.size() && p[i] != ')') {
        const char c = p[i];
        if (c == '|') {
            anyAllQuantified = anyAllQuantified || (atoms > 0 && allQuantified);
            atoms = 0;
            allQuantified = true;
            ++i;
            continue;
        }
        if (c == '^' || c == '$') { ++i; continue; }  // anchors are not atoms
        bool group = false, groupAll = false;
        if (c == '\\') {
            if (i + 1 < p.size() && ((p[i + 1] >= '1' && p[i + 1] <= '9') || (p[i + 1] == 'k' && i + 2 < p.size() && p[i + 2] == '<')))
                *backRef = true;
            i += i + 1 < p.size() ? 2 : 1;
        } else if (c == '[') {
            ++i;
            if (i < p.size() && p[i] == '^') ++i;
            if (i < p.size() && p[i] == ']') ++i;
            while (i < p.size() && p[i] != ']') i += (p[i] == '\\' && i + 1 < p.size()) ? 2 : 1;
            if (i < p.size()) ++i;
        } else if (c == '(') {
            ++i;
            if (i < p.size() && p[i] == '?') {
                ++i;
                if (i < p.size() && p[i] == '<') ++i;
                if (i < p.size() && (p[i] == ':' || p[i] == '=' || p[i] == '!')) ++i;
            }
            group = true;
            groupAll = scanAlternatives(p, i, risky, backRef);
            if (i < p.size()) ++i;  // ')'
        } else {
            ++i;
        }
        const int q = quantifierAt(p, i);
        if (group && q == 2 && groupAll) *risky = true;
        ++atoms;
        // A plain group whose content is itself only quantified atoms (`((a+))*`) counts as quantified (lead default).
        if (q == 0 && !(group && groupAll)) allQuantified = false;
    }
    return anyAllQuantified || (atoms > 0 && allQuantified);
}

// The refusal message for a pattern the validator will not run; empty when it may run.
std::string patternRefusal(const std::string& p) {
    if (p.size() > kMaxPatternBytes) return "pattern is longer than " + std::to_string(kMaxPatternBytes) + " characters";
    bool risky = false, backRef = false;
    for (std::size_t i = 0; i < p.size();) {
        scanAlternatives(p, i, &risky, &backRef);
        if (i < p.size()) ++i;  // an unbalanced ')': keep scanning (the compiler refuses it)
    }
    if (backRef || risky) return "pattern may take unbounded time";
    return {};
}

struct PatternCache {
    std::map<std::string, std::optional<std::regex>> compiled;
    std::deque<std::string> order;  // insertion order, oldest first
};
thread_local PatternCache tPatternCache;

const std::regex* compiled(const std::string& p) {
    auto& cache = tPatternCache;
    auto it = cache.compiled.find(p);
    if (it == cache.compiled.end()) {
        if (cache.compiled.size() >= kMaxCachedPatterns) {
            cache.compiled.erase(cache.order.front());
            cache.order.pop_front();
        }
        std::optional<std::regex> re;
        try { re = std::regex(p, std::regex::ECMAScript); } catch (const std::regex_error&) {}  // the reviewed retained regex (MG-1032)
        it = cache.compiled.emplace(p, std::move(re)).first;
        cache.order.push_back(p);
    }
    return it->second ? &*it->second : nullptr;
}

const std::set<std::string>& knownKeywords() {
    static const std::set<std::string> k = {"type", "properties", "required", "additionalProperties", "propertyNames", "items", "minItems",
                                            "enum", "const", "pattern", "minLength", "maxLength", "minimum", "maximum", "oneOf", "$ref",
                                            "$schema", "$id", "$defs", "title", "description", "$comment"};
    return k;
}

constexpr int kMaxSchemaDepth = 128;

class Validator {
public:
    Validator(const Json& root, std::size_t max) : root_(root), max_(max) {}
    std::vector<Diagnostic> take() { return std::move(ds_); }
    bool full() const { return full_; }

    void check(const Json& s, const Json& v, const std::string& path, int depth) {
        if (full_) return;
        if (depth > kMaxSchemaDepth) { error("mgl.jsonschema.too_deep", "schema recursion deeper than " + std::to_string(kMaxSchemaDepth), path); return; }
        if (s.isBool()) { if (!s.asBool()) error("mgl.jsonschema.additional", "no value is allowed here", path); return; }
        if (!s.isObject()) { error("mgl.jsonschema.unsupported", "schema node is not an object", path); return; }
        for (const auto& [k, sub] : s.asObject())
            if (!knownKeywords().count(k) && k.rfind("x-", 0) != 0) error("mgl.jsonschema.unsupported", "unsupported schema keyword '" + k + "'", path);
        if (s.contains("$ref")) {
            const std::string r = s["$ref"].asString();
            const std::string prefix = "#/$defs/";
            if (r.rfind(prefix, 0) != 0 || !root_["$defs"].contains(r.substr(prefix.size()))) {
                error("mgl.jsonschema.ref", "unresolvable reference '" + r + "'", path);
                return;
            }
            check(root_["$defs"][r.substr(prefix.size())], v, path, depth + 1);
        }
        if (s.contains("type")) {
            const Json& t = s["type"];
            bool ok = false;
            std::string names;
            if (t.isString()) { ok = typeMatches(t.asString(), v); names = t.asString(); }
            else if (t.isArray()) for (const auto& x : t.asArray()) { ok = ok || typeMatches(x.asString(), v); names += (names.empty() ? "" : "|") + x.asString(); }
            if (!ok) { error("mgl.jsonschema.type", "expected " + names, path); return; }
        }
        if (s.contains("const") && !(s["const"] == v)) error("mgl.jsonschema.const", "value " + valueText(v) + " must be " + s["const"].dump(), path);
        if (s.contains("enum")) {
            bool found = false;
            for (const auto& e : s["enum"].asArray()) found = found || e == v;
            if (!found) error("mgl.jsonschema.enum", "value " + valueText(v) + " must be one of " + s["enum"].dump(), path);
        }
        if (v.isString()) {
            const std::string str = v.asString();
            if (s.contains("minLength") && codePoints(str) < static_cast<std::size_t>(s["minLength"].asInt()))
                error("mgl.jsonschema.length", "shorter than " + std::to_string(s["minLength"].asInt()) + " characters", path);
            if (s.contains("maxLength") && codePoints(str) > static_cast<std::size_t>(s["maxLength"].asInt()))
                error("mgl.jsonschema.length", "longer than " + std::to_string(s["maxLength"].asInt()) + " characters", path);
            if (s.contains("pattern")) {
                const std::string refusal = patternRefusal(s["pattern"].asString());
                const std::regex* re = refusal.empty() ? compiled(s["pattern"].asString()) : nullptr;
                if (!refusal.empty()) error("mgl.jsonschema.unsupported", refusal, path);
                else if (!re) error("mgl.jsonschema.unsupported", "pattern is not a valid ECMAScript regular expression", path);
                else if (str.size() > kMaxPatternValueBytes)
                    error("mgl.jsonschema.pattern_bound", "value is longer than " + std::to_string(kMaxPatternValueBytes) + " bytes for a pattern check", path);
                else if (!std::regex_search(str, *re)) error("mgl.jsonschema.pattern", "value " + valueText(v) + " does not match " + s["pattern"].asString(), path);
            }
        }
        if (v.isNumber()) {
            if (s.contains("minimum") && v.asDouble() < s["minimum"].asDouble()) error("mgl.jsonschema.range", "below the minimum " + s["minimum"].dump(), path);
            if (s.contains("maximum") && v.asDouble() > s["maximum"].asDouble()) error("mgl.jsonschema.range", "above the maximum " + s["maximum"].dump(), path);
        }
        if (v.isArray()) {
            const auto& a = v.asArray();
            if (s.contains("minItems") && a.size() < static_cast<std::size_t>(s["minItems"].asInt()))
                error("mgl.jsonschema.min_items", "needs at least " + std::to_string(s["minItems"].asInt()) + " item(s)", path);
            if (s.contains("items"))
                for (std::size_t i = 0; i < a.size() && !full_; ++i) check(s["items"], a[i], path + "/" + std::to_string(i), depth + 1);
        }
        if (v.isObject()) {
            const auto& o = v.asObject();
            if (s.contains("required"))
                for (const auto& r : s["required"].asArray())
                    if (!o.count(r.asString())) error("mgl.jsonschema.required", "missing required field '" + r.asString() + "'", path + "/" + escapePointer(r.asString()));
            const Json& props = s["properties"];
            for (const auto& [k, val] : o) {
                if (full_) break;
                const std::string p = path + "/" + escapePointer(k);
                if (s.contains("propertyNames")) check(s["propertyNames"], Json(k), p, depth + 1);
                if (props.isObject() && props.contains(k)) { check(props[k], val, p, depth + 1); continue; }
                if (s.contains("additionalProperties")) {
                    const Json& ap = s["additionalProperties"];
                    if (ap.isBool() && !ap.asBool()) error("mgl.jsonschema.additional", "unknown field '" + k + "'", p);
                    else if (!ap.isBool()) check(ap, val, p, depth + 1);
                }
            }
        }
        if (s.contains("oneOf")) {
            std::size_t matched = 0;
            for (const auto& branch : s["oneOf"].asArray()) {
                Validator sub(root_, max_);
                sub.check(branch, v, path, depth + 1);
                for (const auto& d : sub.ds_)
                    if (d.code == "mgl.jsonschema.too_deep") { error(d.code, d.message, d.path); return; }  // never hidden by oneOf
                matched += sub.ds_.empty();
            }
            if (matched != 1)
                error("mgl.jsonschema.one_of", matched == 0 ? "value matches none of the allowed forms" : "value matches more than one allowed form", path);
        }
    }

private:
    const Json& root_;
    std::size_t max_;
    std::vector<Diagnostic> ds_;
    bool full_ = false;

    void error(const std::string& code, const std::string& message, const std::string& path) {
        if (full_) return;
        if (ds_.size() >= max_) {
            Diagnostic d;
            d.code = "mgl.too_many_diagnostics";
            d.message = "more than " + std::to_string(max_) + " schema violations";
            ds_.push_back(d);
            full_ = true;
            return;
        }
        Diagnostic d;
        d.code = code;
        d.message = message;
        d.path = path;
        ds_.push_back(std::move(d));
    }
};

}  // namespace

Json mglJsonSchema() {
    static const Json schema = buildSchema();
    return schema;
}

std::string mglSchemaText() { return mglJsonSchema().dump(2) + "\n"; }

std::size_t schemaPatternCacheSize() { return tPatternCache.compiled.size(); }

std::vector<Diagnostic> validateJsonSchema(const Json& schema, const Json& value, std::size_t maxDiagnostics) {
    Validator v(schema, maxDiagnostics == 0 ? 1 : maxDiagnostics);
    v.check(schema, value, "", 0);
    return v.take();
}

}  // namespace mg::mgl
