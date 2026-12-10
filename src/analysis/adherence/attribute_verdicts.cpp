// Brief attribute verdicts (MG-1029 split of brief_adherence.cpp; MG-923, Round 7 G4): key_met and the brief
// targets read from recorded attributes, with Python-compatible text rules. See brief_adherence.h. Read-only,
// deterministic, offline, Qt-free.
#include "midigenesis/analysis/brief_adherence.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <set>
#include <string>

namespace mg::analysis {

namespace {

const char* const kAttrModes[] = {"major", "minor", "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian"};

int letterPc(char c) {
    switch (c) {
        case 'C': return 0;
        case 'D': return 2;
        case 'E': return 4;
        case 'F': return 5;
        case 'G': return 7;
        case 'A': return 9;
        case 'B': return 11;
        default: return -1;
    }
}

// MODE_STEPS: the mode is the major scale started on this degree (semitones); -1 when unknown.
int modeSteps(const std::string& m) {
    if (m == "major" || m == "ionian") return 0;
    if (m == "dorian") return 2;
    if (m == "phrygian") return 4;
    if (m == "lydian") return 5;
    if (m == "mixolydian") return 7;
    if (m == "minor" || m == "aeolian") return 9;
    if (m == "locrian") return 11;
    return -1;
}

std::set<int> scaleSet(int pc, int steps) {
    const int root = ((pc - steps) % 12 + 12) % 12;
    std::set<int> out;
    for (int s : {0, 2, 4, 5, 7, 9, 11}) out.insert((root + s) % 12);
    return out;
}

bool pyIsSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

std::string pyStrip(const std::string& s) {
    std::size_t a = 0, z = s.size();
    while (a < z && pyIsSpace(s[a])) ++a;
    while (z > a && pyIsSpace(s[z - 1])) --z;
    return s.substr(a, z - a);
}

std::string lowerAscii(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Python truthiness of a JSON value (null, false, 0, "", [] and {} are false).
bool truthy(const Json& j) {
    switch (j.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return j.asBool();
        case Json::Type::Int: return j.asInt() != 0;
        case Json::Type::Double: return j.asDouble() != 0.0;
        case Json::Type::String: return !j.asString().empty();
        case Json::Type::Array: return j.size() > 0;
        case Json::Type::Object: return j.size() > 0;
    }
    return false;
}

// `(d.get(k) or {}).get("value")` of an object field.
const Json& valueOf(const Json& attrs, const char* key) {
    static const Json null;
    const Json& f = attrs[key];
    return truthy(f) && f.isObject() ? f["value"] : null;
}

// Python float(x) for a number or a numeric string; nullopt where float() raises.
std::optional<double> pyFloat(const Json& j) {
    if (j.isInt()) return static_cast<double>(j.asInt());
    if (j.type() == Json::Type::Double) return j.asDouble();
    if (j.isBool()) return j.asBool() ? 1.0 : 0.0;
    if (j.isString()) {
        const std::string t = pyStrip(j.asString());
        if (t.empty()) return std::nullopt;
        try {
            std::size_t used = 0;
            const double v = std::stod(t, &used);
            if (used == t.size()) return v;
        } catch (...) {
        }
    }
    return std::nullopt;
}

Json optBool(const std::optional<bool>& b) { return b ? Json(*b) : Json(); }

}  // namespace

Result<std::optional<bool>> attributeKeyMet(const Json& realisedKey, const Json& attrs) {
    using KR = Result<std::optional<bool>>;
    const Json& tonic = attrs["key_tonic"];
    // fullmatch ([A-G])([#b]?)\s+(major|minor) on the stripped text
    const std::string text = pyStrip(realisedKey.isString() ? realisedKey.asString() : std::string());
    if (!truthy(tonic)) return std::optional<bool>{};
    std::size_t i = 0;
    if (text.empty() || letterPc(text[0]) < 0) return std::optional<bool>{};
    int pc = letterPc(text[i++]);
    if (i < text.size() && (text[i] == '#' || text[i] == 'b')) pc += text[i++] == '#' ? 1 : -1;
    const std::size_t ws = i;
    while (i < text.size() && pyIsSpace(text[i])) ++i;
    if (i == ws) return std::optional<bool>{};
    const std::string fam = text.substr(i);
    if (fam != "major" && fam != "minor") return std::optional<bool>{};
    pc = ((pc % 12) + 12) % 12;
    const int tonicPc = static_cast<int>(tonic["pc"].asInt());
    const std::string mode = lowerAscii(valueOf(attrs, "mode").isString() ? valueOf(attrs, "mode").asString() : std::string());
    if (mode.empty() || mode == "major" || mode == "ionian" || mode == "minor" || mode == "aeolian") {
        const std::string family = mode == "ionian" ? "major" : mode == "aeolian" ? "minor" : mode;
        return std::optional<bool>{pc == tonicPc && (family.empty() || family == fam)};
    }
    const int steps = modeSteps(mode);
    if (steps < 0) return KR::fail("lab.attributes.mode", "the stated mode '" + mode + "' is not one of the nine modes");
    return std::optional<bool>{scaleSet(pc, modeSteps(fam)) == scaleSet(tonicPc, steps)};
}

Json briefTargetsFromAttributes(const Json& attrs) {
    Json out = Json::object();
    out["schema"] = "midigenesis.r6.brief_targets.v1";
    out["brief_id"] = attrs["id"];
    for (const auto& [field, name] : {std::pair<const char*, const char*>{"tempo", "tempo_bpm"}, {"metre", "metre"}}) {
        const Json& f = attrs[field];
        if (truthy(f)) {
            Json e = Json::object();
            e["value"] = f["value"];
            e["stated_in_text"] = f["source"].isString() && f["source"].asString() == "text";
            out[name] = e;
        }
    }
    const Json& mode = valueOf(attrs, "mode");
    if (truthy(attrs["key_tonic"]) && truthy(mode)) {
        Json e = Json::object();
        e["value"] = attrs["key_tonic"]["value"].asString() + " " + mode.asString();
        e["stated_in_text"] = true;
        out["key"] = e;
    }
    return out;
}

Json attributesFromBriefTargets(const Json& doc, const std::string& id) {
    Json out = Json::object();
    out["id"] = id;
    for (const char* k : {"tempo", "key_tonic", "mode", "metre"}) out[k] = Json();
    const auto src = [](const Json& f) { return Json(f["stated_in_text"].isBool() && f["stated_in_text"].asBool() ? "text" : "hint"); };
    for (const auto& [field, name] : {std::pair<const char*, const char*>{"tempo_bpm", "tempo"}, {"metre", "metre"}}) {
        const Json& f = doc[field];
        if (f.isObject() && !f["value"].isNull()) {
            Json e = Json::object();
            e["value"] = f["value"];
            e["source"] = src(f);
            out[name] = e;
        }
    }
    const Json& k = doc["key"];
    if (!k.isObject()) return out;
    // KEY_VALUE fullmatch: ([A-G])(#|b|-sharp|-flat)?(?:\s+([A-Za-z]+))?
    const std::string t = pyStrip(truthy(k["value"]) && k["value"].isString() ? k["value"].asString() : std::string());
    if (t.empty() || letterPc(t[0]) < 0) return out;
    std::size_t i = 1;
    int shift = 0;
    for (const auto& [tok, sh] : {std::pair<const char*, int>{"-sharp", 1}, {"-flat", -1}, {"#", 1}, {"b", -1}}) {
        const std::string s(tok);
        if (t.compare(i, s.size(), s) == 0) {
            shift = sh;
            i += s.size();
            break;
        }
    }
    std::string word;
    if (i < t.size()) {
        std::size_t j = i;
        while (j < t.size() && pyIsSpace(t[j])) ++j;
        if (j == i) {
            // "b" read as the flat sign may be followed by letters only through backtracking ("Bb" no; "Cbx"): Python's
            // regex backtracks to no sign, then needs whitespace; with no whitespace the match fails either way.
            return out;
        }
        std::size_t z = j;
        while (z < t.size() && std::isalpha(static_cast<unsigned char>(t[z]))) ++z;
        if (z == j || z != t.size()) return out;
        word = t.substr(j);
    }
    const char* sign = shift == 1 ? "#" : shift == -1 ? "b" : "";
    Json tonic = Json::object();
    tonic["value"] = std::string(1, t[0]) + sign;
    tonic["pc"] = static_cast<std::int64_t>(((letterPc(t[0]) + shift) % 12 + 12) % 12);
    tonic["source"] = src(k);
    out["key_tonic"] = tonic;
    const std::string lw = lowerAscii(word);
    if (!word.empty() && std::find(std::begin(kAttrModes), std::end(kAttrModes), lw) != std::end(kAttrModes)) {
        Json m = Json::object();
        m["value"] = lw;
        m["source"] = src(k);
        out["mode"] = m;
    }
    return out;
}

Result<Json> labAttributeVerdicts(AttributeRule rule, const Json& attrs, const Json& adherence) {
    const Json& svp = adherence["score_vs_plan"];
    const Json& pvb = adherence["plan_vs_brief"];
    const Json& realKey = adherence["realised_key"]["key"];
    const Json& declKey = adherence["declared_key"];
    const std::optional<double> realTempo = pyFloat(svp["tempo"]["actual"]);
    const Json& realMetre = svp["metre"]["actual"];

    Json out = Json::object();
    out["schema"] = kLabAttributesSchema;
    out["rule"] = rule == AttributeRule::E56 ? "e56" : rule == AttributeRule::E57 ? "e57" : "e63";
    Json realised = Json::object();
    realised["key"] = realKey.isString() ? realKey : Json();
    realised["tempo"] = realTempo ? Json(*realTempo) : Json();
    realised["metre"] = realMetre;
    out["realised"] = realised;
    auto km = attributeKeyMet(realKey, attrs);
    if (!km) return km.error();
    out["key_met"] = optBool(km.value());

    const auto keyStated = [](const Json& a) -> Json {
        if (!truthy(a["key_tonic"])) return Json();
        const Json& m = valueOf(a, "mode");
        return Json(a["key_tonic"]["value"].asString() + (truthy(m) && m.isString() ? " " + m.asString() : std::string()));
    };
    const auto row = [](const char* name, Json stated, Json real, Json met) {
        Json r = Json::object();
        r["name"] = name;
        r["stated"] = std::move(stated);
        r["realised"] = std::move(real);
        r["met"] = std::move(met);
        return r;
    };
    Json rows = Json::array();
    if (rule == AttributeRule::E56) {
        Json decl = Json::array();
        for (const char* f : {"tempo", "metre"}) {
            const bool stated = !attrs[f].isNull();
            const Json& side = pvb[f];
            const Json met = stated ? Json(side["pass"].isBool() && side["pass"].asBool()) : Json();
            rows.push(row(f, valueOf(attrs, f), side["actual"], met));
            decl.push(row(f, valueOf(attrs, f), side["actual"], met));
        }
        rows.push(row("key", keyStated(attrs), realised["key"], out["key_met"]));
        auto dk = attributeKeyMet(declKey, attrs);
        if (!dk) return dk.error();
        decl.push(row("key", keyStated(attrs), declKey.isString() ? declKey : Json(), optBool(dk.value())));
        out["declared"] = decl;
        out["declared_key_met"] = optBool(dk.value());
    } else {
        Json a = attrs;  // e57: the row as given; e63: text_attrs (text-stated only, a mode needs its tonic)
        if (rule == AttributeRule::E63) {
            a = Json::object();
            for (const char* k : {"key_tonic", "mode", "tempo", "metre"}) {
                const Json& f = attrs[k];
                if (truthy(f) && f.isObject() && f["source"].isString() && f["source"].asString() == "text") a[k] = f;
            }
            if (a.contains("mode") && !a.contains("key_tonic")) a.mutObject().erase("mode");
            a["id"] = attrs["id"];
        }
        const auto has = [&](const char* k) { return rule == AttributeRule::E63 ? a.contains(k) : truthy(a[k]); };
        // tempo, metre
        Json tempoMet, metreMet;
        if (has("tempo")) {
            const auto want = pyFloat(a["tempo"]["value"]);
            if (!want) return Result<Json>::fail("lab.attributes.tempo", "the stated tempo is not a number");
            tempoMet = Json(realTempo.has_value() && std::fabs(*realTempo - *want) <= 0.5);
        }
        if (has("metre")) metreMet = Json(realMetre == a["metre"]["value"]);
        if (rule == AttributeRule::E57) {
            Json keyMetJ;
            if (truthy(a["key_tonic"])) keyMetJ = Json(km.value().value_or(false));
            rows.push(row("tempo", valueOf(a, "tempo"), realised["tempo"], tempoMet));
            rows.push(row("metre", valueOf(a, "metre"), realMetre, metreMet));
            rows.push(row("key", keyStated(a), realised["key"], keyMetJ));
        } else {
            Json tonicMet, modeMet;
            if (a.contains("key_tonic")) {
                const Json& mode = valueOf(a, "mode");
                const std::string m = mode.isString() ? mode.asString() : std::string();
                const bool church = truthy(mode) && m != "major" && m != "minor" && m != "ionian" && m != "aeolian";
                Json t = Json::object();
                t["key_tonic"] = a["key_tonic"];
                if (church) {
                    Json mv = Json::object();
                    mv["value"] = mode;
                    t["mode"] = mv;
                } else {
                    t["mode"] = Json();
                }
                auto r = attributeKeyMet(realKey, t);
                if (!r) return r.error();
                tonicMet = Json(r.value().value_or(false));
            }
            if (a.contains("mode")) {
                auto r = attributeKeyMet(realKey, a);
                if (!r) return r.error();
                modeMet = Json(r.value().value_or(false));
            }
            rows.push(row("key_tonic", valueOf(a, "key_tonic"), realised["key"], tonicMet));
            rows.push(row("mode", valueOf(a, "mode"), realised["key"], modeMet));
            rows.push(row("tempo", valueOf(a, "tempo"), realised["tempo"], tempoMet));
            rows.push(row("metre", valueOf(a, "metre"), realMetre, metreMet));
        }
    }
    out["attributes"] = rows;
    int stated = 0, met = 0;
    for (const auto& r : rows.asArray()) {
        if (r["met"].isNull()) continue;
        ++stated;
        met += r["met"].asBool() ? 1 : 0;
    }
    for (const auto& r : rows.asArray()) {
        if (r["name"].asString() == "tempo") out["tempo_pass"] = r["met"];
        if (r["name"].asString() == "metre") out["metre_pass"] = r["met"];
    }
    out["share"] = stated ? Json(static_cast<double>(met) / static_cast<double>(stated)) : Json();
    out["all_met"] = Json(stated > 0 && met == stated);
    return out;
}

}  // namespace mg::analysis
