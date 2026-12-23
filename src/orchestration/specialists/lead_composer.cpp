// Lead composer role (MG-203). See include/midigenesis/orchestration/lead_composer.h and
// specs/203-mg-203-lead-composer (spec Clarifications define the form, mood and constraint rules).
// Original rules: the form weights, energy curves, harmony templates and hook patterns below are this project's own
// choices (formal-function vocabulary after Caplin 1998, S017; planning layer framing after S043/S044; narrative
// arcs as a research direction, S062). No published coefficients, songs or artist styles are reproduced.
#include "midigenesis/orchestration/lead_composer.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <map>
#include <set>
#include <cstdlib>
#include <sstream>

#include "midigenesis/ai/ai.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

const std::vector<std::string> kTypes = {"intro", "verse", "chorus", "bridge", "build", "breakdown", "climax", "outro", "theme"};
constexpr double kDefaultSeconds = 180.0;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}
double round3(double x) { return std::round(x * 1000.0) / 1000.0; }
double clamp01(double x) { return std::clamp(x, 0.0, 1.0); }
std::string fmtNumber(double v) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(2) << v;
    std::string s = o.str();
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
bool isKnownType(const std::string& t) { return std::find(kTypes.begin(), kTypes.end(), t) != kTypes.end(); }

double typeWeight(const std::string& t) {
    if (t == "verse" || t == "chorus" || t == "climax" || t == "theme") return 2.0;
    if (t == "bridge") return 1.5;
    return 1.0;  // intro, build, breakdown, outro
}
std::string narrativeRoleOf(const std::string& t) {
    if (t == "intro") return "establish";
    if (t == "verse") return "develop";
    if (t == "chorus" || t == "theme") return "statement";
    if (t == "bridge") return "contrast";
    if (t == "build") return "rise";
    if (t == "breakdown") return "release";
    if (t == "climax") return "climax";
    return "resolve";  // outro
}
std::string roleDescription(const std::string& r) {
    if (r == "establish") return "establishes key, pulse and colour";
    if (r == "develop") return "develops the hook in a lower register";
    if (r == "statement") return "states the hook in full";
    if (r == "contrast") return "contrasts with new harmony";
    if (r == "rise") return "raises energy towards the peak";
    if (r == "release") return "releases tension and thins the texture";
    if (r == "climax") return "reaches the energy peak";
    return "resolves to the tonic";
}

// ---------------- mood mapping (spec Clarifications) ----------------
struct MoodMap {
    std::string group;  // calm | dark | bright | tense | ""
    double energyScale = 1.0, tension = 0.0;
    std::string mode;   // "major" | "minor" | ""
    int tempoBand = 0;  // -1 lower third, +1 upper third, 0 profile default
};
MoodMap moodMap(const std::string& mood) {
    const std::string m = lower(mood);
    for (const char* w : {"calm", "peaceful", "dreamy", "relaxed"})
        if (m == w) return {"calm", 0.8, 0.0, "major", -1};
    for (const char* w : {"dark", "sad", "melancholic", "nostalgic"})
        if (m == w) return {"dark", 1.0, 0.1, "minor", 0};
    for (const char* w : {"happy", "bright", "uplifting", "joyful"})
        if (m == w) return {"bright", 1.0, 0.0, "major", 1};
    for (const char* w : {"tense", "aggressive", "energetic", "epic"})
        if (m == w) return {"tense", 1.1, 0.15, "", 1};
    return {};
}
std::string moodMappingText(const std::string& mood) {
    const MoodMap m = moodMap(mood);
    if (m.group.empty()) return "mood '" + mood + "' has no mapping; recorded only";
    std::string s = "mood '" + mood + "' (" + m.group + " group): energy x" + fmtNumber(m.energyScale) + ", tension +" + fmtNumber(m.tension);
    if (!m.mode.empty()) s += ", " + m.mode + " key by default";
    if (m.tempoBand < 0) s += ", tempo in the lower third of the genre range";
    if (m.tempoBand > 0) s += ", tempo in the upper third of the genre range";
    return s;
}

// ---------------- harmony templates (original) ----------------
struct Template {
    std::vector<std::string> romans;
    std::string cadence;
};
Template harmonyTemplate(const std::string& role, bool minor, bool eight) {
    if (!minor) {
        if (role == "establish") return {{"I", "vi", "IV", "V"}, "half"};
        if (role == "develop") return {{"I", "IV", "vi", "V"}, "half"};
        if (role == "statement") return eight ? Template{{"I", "V", "vi", "IV", "ii", "IV", "V", "I"}, "authentic"} : Template{{"I", "IV", "V", "I"}, "authentic"};
        if (role == "contrast") return {{"vi", "IV", "I", "V"}, "half"};
        if (role == "rise") return {{"IV", "V", "vi", "V"}, "half"};
        if (role == "climax") return eight ? Template{{"IV", "V", "I", "vi", "ii", "IV", "V", "I"}, "authentic"} : Template{{"vi", "ii", "V", "I"}, "authentic"};
        if (role == "release") return {{"I", "vi", "IV", "I"}, "plagal"};
        return {{"I", "IV", "V", "I"}, "authentic"};
    }
    if (role == "establish") return {{"i", "VI", "iv", "V"}, "half"};
    if (role == "develop") return {{"i", "iv", "VI", "V"}, "half"};
    if (role == "statement") return eight ? Template{{"i", "VI", "III", "VII", "iv", "VI", "V", "i"}, "authentic"} : Template{{"i", "iv", "V", "i"}, "authentic"};
    if (role == "contrast") return {{"VI", "III", "VII", "V"}, "half"};
    if (role == "rise") return {{"iv", "VI", "VII", "V"}, "half"};
    if (role == "climax") return eight ? Template{{"VI", "VII", "i", "iv", "VI", "iv", "V", "i"}, "authentic"} : Template{{"VI", "iv", "V", "i"}, "authentic"};
    if (role == "release") return {{"i", "VI", "iv", "i"}, "plagal"};
    return {{"i", "iv", "V", "i"}, "authentic"};
}

// ---------------- hook patterns (original) ----------------
const std::vector<std::vector<int>> kHookPatterns = {
    {0, 2, 4, 2, 1, 0, -1, 0}, {4, 3, 2, 1, 2, 4, 5, 4}, {0, 4, 3, 2, 0, 1, 2, 0},
    {2, 2, 4, 5, 4, 2, 1, 0}, {0, -2, 0, 2, 4, 2, 0, -1}, {4, 5, 4, 2, 0, 2, 1, 0}};

std::string pitchName(int midi, bool flats) {
    return theory::spellPitchClass(theory::pc(midi), flats) + std::to_string(midi / 12 - 1);
}

// ---------------- form allocation ----------------
// Groups of 4 bars per section: 1..8 each, proportional to weights, summing to `units`. Requires n <= units <= 8n.
std::vector<int> allocate(const std::vector<double>& weights, int units) {
    const std::size_t n = weights.size();
    double total = 0;
    for (double w : weights) total += w;
    std::vector<double> ideal(n);
    std::vector<int> g(n);
    int sum = 0;
    for (std::size_t i = 0; i < n; ++i) {
        ideal[i] = units * weights[i] / total;
        g[i] = std::clamp(static_cast<int>(std::lround(ideal[i])), 1, 8);
        sum += g[i];
    }
    while (sum < units) {
        std::size_t best = n;
        for (std::size_t i = 0; i < n; ++i)
            if (g[i] < 8 && (best == n || ideal[i] - g[i] > ideal[best] - g[best])) best = i;
        ++g[best];
        ++sum;
    }
    while (sum > units) {
        std::size_t best = n;
        for (std::size_t i = 0; i < n; ++i)
            if (g[i] > 1 && (best == n || ideal[i] - g[i] < ideal[best] - g[best])) best = i;
        --g[best];
        --sum;
    }
    return g;
}

std::vector<std::string> defaultForm(int units, int& cycles) {
    cycles = 0;
    if (units == 1) return {"theme"};
    if (units == 2) return {"verse", "chorus"};
    if (units == 3) return {"intro", "verse", "chorus"};
    if (units <= 6) return {"intro", "verse", "chorus", "outro"};
    if (units < 12) {
        cycles = 1;
        return {"intro", "verse", "chorus", "climax", "outro"};
    }
    int k = 1;
    while (units * 2.0 / (6.5 + 4.0 * k) > 8.0) ++k;
    cycles = k;
    std::vector<std::string> f = {"intro"};
    for (int i = 0; i < k; ++i) {
        f.push_back("verse");
        f.push_back("chorus");
    }
    for (const char* t : {"bridge", "build", "climax", "outro"}) f.push_back(t);
    return f;
}

std::string shapeRationale(EnergyShape s) {
    switch (s) {
        case EnergyShape::Arch: return "default arch: rise to one climax in the last part, then release";
        case EnergyShape::Build: return "continuous build to the end";
        case EnergyShape::Wave: return "alternating low and high sections";
        case EnergyShape::Steady: return "steady energy";
        case EnergyShape::LateClimax: return "late climax after a long restrained span";
    }
    return {};
}

// Piecewise-linear curve through (0, a), (peak, top), (1, z) evaluated at p.
double peakCurve(double p, double peak, double a, double top, double z) {
    if (p <= peak) return peak <= 0 ? top : a + (top - a) * (p / peak);
    return peak >= 1 ? top : top + (z - top) * ((p - peak) / (1 - peak));
}

struct ArtistMarkerHit {
    bool hit = false;
    std::string marker;
};
ArtistMarkerHit artistMarker(const std::string& text) {
    const std::string l = lower(text);
    for (const char* m : {"in the style of", "sounds like", "sound like", "cover of", "like the song"})
        if (l.find(m) != std::string::npos) return {true, m};
    return {};
}

IntentConstraint makeConstraint(std::string id, ConstraintKind kind, std::string value, bool hard, std::string owner, std::string rationale) {
    IntentConstraint c;
    c.id = std::move(id);
    c.kind = kind;
    if (value.size() > kMaxConstraintValueBytes) {
        value.resize(kMaxConstraintValueBytes - 3);
        value += "...";
    }
    c.value = std::move(value);
    c.hard = hard;
    c.owner = std::move(owner);
    c.rationale = std::move(rationale);
    return c;
}

std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }

// Provider suggestion (validated).
struct Suggestion {
    std::vector<std::string> form;
    std::vector<double> weights;
    std::optional<EnergyShape> shape;
    std::vector<std::string> narrative;
};
std::optional<std::string> parseSuggestion(const Json& j, Suggestion& s) {
    const Json& f = j["form"];
    if (!f.isArray() || f.size() == 0 || f.size() > kMaxSections) return "form must be an array of 1..64 entries";
    for (const auto& e : f.asArray()) {
        if (!e.isObject() || !e["type"].isString() || !e["weight"].isNumber()) return "form entries need a type and a weight";
        const std::string t = e["type"].asString();
        const double w = e["weight"].asDouble();
        if (!isKnownType(t)) return "unknown section type '" + t.substr(0, 32) + "'";
        if (!(w >= 0.5 && w <= 4.0)) return "weight outside 0.5..4";
        s.form.push_back(t);
        s.weights.push_back(w);
    }
    if (j.contains("energy_shape") && !j["energy_shape"].isNull()) {
        if (!j["energy_shape"].isString()) return "energy_shape must be a string";
        s.shape = energyShapeFromName(j["energy_shape"].asString());
        if (!s.shape) return "unknown energy shape";
    }
    if (j.contains("narrative") && !j["narrative"].isNull()) {
        const Json& n = j["narrative"];
        if (!n.isArray() || n.size() != s.form.size()) return "narrative must have one sentence per form entry";
        for (const auto& e : n.asArray()) {
            if (!e.isString()) return "narrative entries must be strings";
            const std::string t = e.asString();
            if (t.empty() || t.size() > 200 || !mgl::isValidUtf8(t)) return "narrative sentences must be 1..200 bytes of UTF-8";
            if (std::any_of(t.begin(), t.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20; })) return "narrative contains control characters";
            if (artistMarker(t).hit) return "narrative references an artist or song";
            s.narrative.push_back(t);
        }
    }
    return std::nullopt;
}

Json suggestionSchema() {
    auto str = [](std::string type) {
        Json o = Json::object();
        o["type"] = type;
        return o;
    };
    Json types = Json::array();
    for (const auto& t : kTypes) types.push(t);
    Json item = Json::object();
    item["type"] = "object";
    Json props = Json::object();
    Json typeProp = str("string");
    typeProp["enum"] = types;
    props["type"] = typeProp;
    Json w = str("number");
    w["minimum"] = 0.5;
    w["maximum"] = 4.0;
    props["weight"] = w;
    item["properties"] = props;
    Json req = Json::array();
    req.push("type");
    req.push("weight");
    item["required"] = req;
    item["additionalProperties"] = false;
    Json form = str("array");
    form["items"] = item;
    form["minItems"] = 1;
    form["maxItems"] = static_cast<int>(kMaxSections);
    Json shapes = Json::array();
    for (const char* s : {"arch", "build", "wave", "steady", "late_climax"}) shapes.push(s);
    Json shape = str("string");
    shape["enum"] = shapes;
    Json narr = str("array");
    Json ni = str("string");
    ni["maxLength"] = 200;
    narr["items"] = ni;
    Json root = Json::object();
    root["type"] = "object";
    Json rp = Json::object();
    rp["form"] = form;
    rp["energy_shape"] = shape;
    rp["narrative"] = narr;
    root["properties"] = rp;
    Json rr = Json::array();
    rr.push("form");
    root["required"] = rr;
    root["additionalProperties"] = false;
    return root;
}

const char* kSystemPrompt =
    "You are the lead composer role of an offline-first MIDI composition tool. Given a symbolic brief as JSON, suggest a "
    "song form for an original piece. Answer with one JSON object only: {\"form\": [{\"type\": one of intro, verse, chorus, "
    "bridge, build, breakdown, climax, outro, theme; \"weight\": relative length 0.5 to 4}], \"energy_shape\": one of arch, "
    "build, wave, steady, late_climax, \"narrative\": [one short sentence per form entry]}. Use genre terms only; never "
    "reference artists, bands or existing songs.";

bool feasible(std::size_t n, int units) { return n >= 1 && n <= kMaxSections && static_cast<int>(n) <= units && units <= static_cast<int>(n) * 8; }

}  // namespace

std::string energyShapeName(EnergyShape s) {
    switch (s) {
        case EnergyShape::Arch: return "arch";
        case EnergyShape::Build: return "build";
        case EnergyShape::Wave: return "wave";
        case EnergyShape::Steady: return "steady";
        case EnergyShape::LateClimax: return "late_climax";
    }
    return "arch";
}

std::optional<EnergyShape> energyShapeFromName(std::string_view name) {
    for (auto s : {EnergyShape::Arch, EnergyShape::Build, EnergyShape::Wave, EnergyShape::Steady, EnergyShape::LateClimax})
        if (name == energyShapeName(s)) return s;
    return std::nullopt;
}

std::string checkStatusName(CheckStatus s) {
    switch (s) {
        case CheckStatus::Satisfied: return "satisfied";
        case CheckStatus::Violated: return "violated";
        case CheckStatus::Recorded: return "recorded";
    }
    return "recorded";
}

LeadResult planComposition(const CompositionBrief& brief, const RoleContext& ctx) {
    LeadResult out;
    auto refuse = [&](std::string code, std::string message) {
        out.error = LeadError{std::move(code), std::move(message)};
        return out;
    };
    LeadPlan lp;
    lp.seed = ctx.seed;
    lp.provenance.role = kLeadComposerRole;
    const std::string user = kUserAuthor;
    const std::string lead = kLeadComposerRole;

    // 1. brief resolution: explicit fields, then free text compiled locally (never sent anywhere)
    CompositionBrief b = brief;
    if (!b.text.empty()) {
        if (auto hit = artistMarker(b.text); hit.hit)
            return refuse("orch.lead.artist_reference", "the brief references an artist or song ('" + hit.marker +
                                                            "'); describe genre, mood and form instead (no artist imitation)");
        const ai::ConstraintSet cs = ai::compilePrompt(b.text, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current,
                                                       static_cast<ai::RequestReading>(b.reading));  // MG-3948
        if (!b.genre && cs.genre) b.genre = cs.genre;
        if (!b.tempo && cs.tempo) b.tempo = cs.tempo;
        if (!b.key && cs.key) b.key = cs.key;
        if (!b.durationSeconds && cs.durationSeconds) b.durationSeconds = cs.durationSeconds;
        if (!b.meter && cs.meter) b.meter = cs.meter;
        if (!b.mood && cs.mood) b.mood = cs.mood;
        for (const auto& c : cs.conflicts) lp.notes.push_back("brief text conflict: " + c);
    }

    // 2. genre profile
    std::optional<gen::GenrePreset> preset;
    if (b.genre) {
        const std::string want = lower(*b.genre);
        std::string wantId = want;
        std::replace(wantId.begin(), wantId.end(), ' ', '_');
        // MG-634: every catalogued profile (the brief text resolves through the alias table to any of them), not
        // only the ten historical presets.
        for (const auto& g : gen::genreProfiles())
            if (g.preset.id == wantId || lower(g.preset.name) == want) preset = g.preset;
        if (!preset) {
            std::string known;
            for (const auto& g : gen::genreProfiles()) known += (known.empty() ? "" : ", ") + g.preset.id;
            return refuse("orch.lead.unknown_genre", "unknown genre '" + b.genre->substr(0, 64) + "'; known profiles: " + known);
        }
        lp.userConstraints.push_back(makeConstraint("genre", ConstraintKind::Genre, preset->id, true, user, "explicit in the brief"));
    } else {
        preset = gen::findPreset("synthwave").value();
        lp.leadConstraints.push_back(makeConstraint("genre", ConstraintKind::Genre, preset->id, false, lead, "no genre in the brief; default profile '" + preset->id + "'"));
    }
    lp.genre = preset->id;
    lp.genreName = preset->name;
    lp.notes.push_back("genre profile '" + preset->id + "': " + preset->description);

    // 3. mood
    MoodMap mm;
    if (b.mood) {
        lp.mood = *b.mood;
        mm = moodMap(*b.mood);
        lp.moodMapping = moodMappingText(*b.mood);
        lp.userConstraints.push_back(makeConstraint("mood", ConstraintKind::Mood, lower(*b.mood), true, user, "explicit in the brief"));
        lp.notes.push_back(lp.moodMapping);
    }

    // 4. tempo
    if (b.tempo) {
        if (!(*b.tempo >= 20.0 && *b.tempo <= 300.0)) return refuse("orch.lead.bad_tempo", "tempo must be 20..300 BPM");
        lp.tempo = *b.tempo;
        lp.userConstraints.push_back(makeConstraint("tempo", ConstraintKind::Tempo, fmtNumber(lp.tempo), true, user, "explicit in the brief"));
        if (mm.tempoBand != 0) {
            const double third = (preset->tempoMax - preset->tempoMin) / 3.0;
            const bool inBand = mm.tempoBand < 0 ? lp.tempo <= preset->tempoMin + third : lp.tempo >= preset->tempoMax - third;
            if (!inBand) lp.notes.push_back("conflict: mood '" + lp.mood + "' suggests a " + (mm.tempoBand < 0 ? "slower" : "faster") + " tempo; explicit " + fmtNumber(lp.tempo) + " BPM kept");
        }
    } else {
        double t = preset->tempoDefault;
        std::string why = "default tempo of the '" + preset->id + "' profile";
        if (mm.tempoBand != 0) {
            const double span = preset->tempoMax - preset->tempoMin;
            t = mm.tempoBand < 0 ? preset->tempoMin + span / 6.0 : preset->tempoMax - span / 6.0;
            why = "mood '" + lp.mood + "': " + (mm.tempoBand < 0 ? "lower" : "upper") + " third of the '" + preset->id + "' range " +
                  fmtNumber(preset->tempoMin) + "-" + fmtNumber(preset->tempoMax);
        }
        lp.tempo = std::round(t);
        lp.leadConstraints.push_back(makeConstraint("tempo", ConstraintKind::Tempo, fmtNumber(lp.tempo), false, lead, why));
    }

    // 5. meter
    if (b.meter) {
        const auto [n, d] = *b.meter;
        const bool denOk = d == 1 || d == 2 || d == 4 || d == 8 || d == 16 || d == 32;
        if (n < 1 || n > 32 || !denOk) return refuse("orch.lead.bad_meter", "meter numerator must be 1..32 and denominator 1, 2, 4, 8, 16 or 32");
        lp.meterNumerator = n;
        lp.meterDenominator = d;
        lp.userConstraints.push_back(makeConstraint("meter", ConstraintKind::Meter, std::to_string(n) + "/" + std::to_string(d), true, user, "explicit in the brief"));
    } else {
        lp.leadConstraints.push_back(makeConstraint("meter", ConstraintKind::Meter, "4/4", false, lead, "default meter"));
    }

    // 6. key
    if (b.key) {
        if (b.key->tonic < 0 || b.key->tonic > 11 || !theory::findScale(b.key->scale).ok() || !mgl::isEnumWord(b.key->scale))
            return refuse("orch.lead.bad_key", "unknown key '" + std::to_string(b.key->tonic) + " " + b.key->scale.substr(0, 32) + "'");
        lp.key = *b.key;
        lp.userConstraints.push_back(makeConstraint("key", ConstraintKind::Key, keyText(lp.key), true, user, "explicit in the brief"));
        if (!mm.mode.empty() && (lp.key.scale == "major" || lp.key.scale == "minor") && lp.key.scale != mm.mode)
            lp.notes.push_back("conflict: mood '" + lp.mood + "' suggests a " + mm.mode + " key; explicit " + keyText(lp.key) + " kept");
    } else {
        lp.key = preset->defaultKey;
        std::string why = "default key of the '" + preset->id + "' profile";
        if (!mm.mode.empty()) {
            lp.key.scale = mm.mode;
            why = "tonic of the '" + preset->id + "' profile, " + mm.mode + " for mood '" + lp.mood + "'";
        }
        lp.leadConstraints.push_back(makeConstraint("key", ConstraintKind::Key, keyText(lp.key), false, lead, why));
    }

    // 7. duration and target bars
    const double qpb = lp.meterNumerator * 4.0 / lp.meterDenominator;
    if (b.durationSeconds) {
        if (!(*b.durationSeconds >= 2.0 && *b.durationSeconds <= kMaxDurationSeconds)) return refuse("orch.lead.bad_duration", "duration must be 2..1200 seconds");
        lp.targetSeconds = *b.durationSeconds;
        lp.userConstraints.push_back(makeConstraint("duration", ConstraintKind::Duration, fmtNumber(lp.targetSeconds), true, user, "explicit in the brief"));
    } else {
        lp.targetSeconds = kDefaultSeconds;
        lp.leadConstraints.push_back(makeConstraint("duration", ConstraintKind::Duration, fmtNumber(kDefaultSeconds), false, lead, "default duration (3 minutes)"));
    }
    const double rawBars = lp.targetSeconds * lp.tempo / 60.0 / qpb;
    const int units = std::max(1, static_cast<int>(std::lround(rawBars / 4.0)));
    lp.targetBars = units * 4;

    // 8. form type validation
    for (const auto& t : b.form)
        if (!isKnownType(lower(t))) return refuse("orch.lead.bad_form", "unknown section type '" + t.substr(0, 32) + "'");
    if (!b.form.empty() && !feasible(b.form.size(), units))
        return refuse("orch.lead.bad_form", "the requested form of " + std::to_string(b.form.size()) + " sections cannot fill " + std::to_string(lp.targetBars) +
                                                " bars with sections of 4..32 bars");

    // 9. ensemble roles (exclusions)
    std::vector<gen::RoleSpec> roles;
    for (const auto& r : preset->roles)
        if (std::find(b.exclude.begin(), b.exclude.end(), r.role) == b.exclude.end()) roles.push_back(r);
    if (roles.empty()) return refuse("orch.lead.no_roles", "every role of the '" + preset->id + "' profile is excluded");
    {
        std::vector<TrackRole> ex = b.exclude;
        std::sort(ex.begin(), ex.end());
        ex.erase(std::unique(ex.begin(), ex.end()), ex.end());
        for (auto r : ex) lp.userConstraints.push_back(makeConstraint("exclude_" + roleName(r), ConstraintKind::Exclude, roleName(r), true, user, "explicit in the brief"));
    }
    if (!b.form.empty()) {
        std::string v;
        for (const auto& t : b.form) v += (v.empty() ? "" : " ") + lower(t);
        lp.userConstraints.push_back(makeConstraint("form", ConstraintKind::Form, v, true, user, "explicit in the brief"));
    }
    if (b.energy) lp.userConstraints.push_back(makeConstraint("energy_shape", ConstraintKind::Energy, energyShapeName(*b.energy), true, user, "explicit in the brief"));

    // 10. optional provider suggestion (minimized symbolic brief; explicit fields win)
    Suggestion sug;
    bool useSuggestion = false;
    if (ctx.provider && (b.form.empty() || !b.energy)) {
        Json sym = Json::object();
        sym["genre"] = preset->id;
        sym["mood"] = b.mood ? Json(lower(*b.mood)) : Json();
        sym["tempo"] = lp.tempo;
        sym["key"] = keyText(lp.key);
        sym["meter"] = std::to_string(lp.meterNumerator) + "/" + std::to_string(lp.meterDenominator);
        sym["target_bars"] = lp.targetBars;
        Json rf = Json::array();
        for (const auto& t : b.form) rf.push(lower(t));
        sym["requested_form"] = rf;
        sym["energy_shape"] = b.energy ? Json(energyShapeName(*b.energy)) : Json();
        Json ex = Json::array();
        for (const auto& r : b.exclude) ex.push(roleName(r));
        sym["exclude"] = ex;
        ai::StructuredRequest req;
        req.model = ctx.model;
        req.system = kSystemPrompt;
        req.turns = {{"user", sym.dump()}};
        req.outputSchema = suggestionSchema();
        req.maxTokens = ctx.budget.maxOutputTokens;
        const ProviderAnswer ans = askProvider(*ctx.provider, std::move(req), ctx.budget, lp.provenance, ctx.tools.get());
        if (!ans.ok) {
            lp.provenance.fallbackReason = ans.failure;
        } else if (auto bad = parseSuggestion(ans.data, sug)) {
            lp.provenance.source = ProvenanceSource::Offline;
            lp.provenance.fallbackReason = "invalid suggestion: " + *bad;
        } else if (b.form.empty() && !feasible(sug.form.size(), units)) {
            lp.provenance.source = ProvenanceSource::Offline;
            lp.provenance.fallbackReason = "suggested form cannot fill the duration";
        } else {
            useSuggestion = true;
        }
        if (!useSuggestion) lp.notes.push_back("provider suggestion not used (" + lp.provenance.fallbackReason + "); offline plan");
    } else if (ctx.provider) {
        lp.notes.push_back("provider not consulted: form and energy shape are explicit");
    }

    // 11. form
    std::vector<std::string> form;
    std::vector<double> weights;
    std::string formWhy;
    if (!b.form.empty()) {
        for (const auto& t : b.form) {
            form.push_back(lower(t));
            weights.push_back(typeWeight(lower(t)));
        }
    } else if (useSuggestion) {
        form = sug.form;
        weights = sug.weights;
        formWhy = "suggested by " + lp.provenance.label();
    } else {
        int cycles = 0;
        form = defaultForm(units, cycles);
        if (5 + 2 * static_cast<std::size_t>(cycles) > kMaxSections && cycles > 1)
            return refuse("orch.lead.bad_duration", "the duration needs more than 64 sections of at most 32 bars");
        for (const auto& t : form) weights.push_back(typeWeight(t));
        formWhy = cycles > 1 ? "default long-form template with " + std::to_string(cycles) + " verse-chorus cycles" : "default form for " + std::to_string(lp.targetBars) + " bars";
    }
    if (!feasible(form.size(), units)) return refuse("orch.lead.bad_duration", "the duration cannot be divided into sections of 4..32 bars");
    const std::vector<int> groups = allocate(weights, units);

    std::map<std::string, int> typeCount, typeSeen;
    for (const auto& t : form) ++typeCount[t];
    int bar = 0;
    for (std::size_t i = 0; i < form.size(); ++i) {
        PlannedSection s;
        s.type = form[i];
        s.name = upper(s.type) + (typeCount[s.type] > 1 ? std::to_string(++typeSeen[s.type]) : "");
        s.narrativeRole = narrativeRoleOf(s.type);
        s.startBar = bar;
        s.bars = groups[i] * 4;
        bar += s.bars;
        lp.sections.push_back(s);
    }
    lp.totalBars = bar;
    lp.plannedSeconds = lp.totalBars * qpb * 60.0 / lp.tempo;
    const std::size_t n = lp.sections.size();
    auto mid = [&](std::size_t i) { return (lp.sections[i].startBar + lp.sections[i].bars / 2.0) / lp.totalBars; };

    // 12. energy shape and climax
    lp.energyShape = b.energy ? *b.energy : (useSuggestion && sug.shape ? *sug.shape : EnergyShape::Arch);
    if (!b.energy) {
        const std::string why = useSuggestion && sug.shape ? "suggested by " + lp.provenance.label() : shapeRationale(lp.energyShape);
        lp.leadConstraints.push_back(makeConstraint("energy_shape", ConstraintKind::Energy, energyShapeName(lp.energyShape), false, lead, why));
    }
    std::size_t climax = n - 1;
    {
        bool found = false;
        for (std::size_t i = n; i-- > 0;)
            if (lp.sections[i].type == "climax") { climax = i; found = true; break; }
        if (!found)
            for (std::size_t i = n; i-- > 0;)
                if (lp.sections[i].type == "chorus" || lp.sections[i].type == "theme") { climax = i; found = true; break; }
        if (!found) {
            double best = 2.0;
            for (std::size_t i = 0; i < n; ++i)
                if (std::abs(mid(i) - 0.7) < best) { best = std::abs(mid(i) - 0.7); climax = i; }
        }
    }
    if (lp.energyShape == EnergyShape::LateClimax && mid(climax) < 0.75) {
        std::size_t lastNonOutro = n - 1;
        while (lastNonOutro > 0 && lp.sections[lastNonOutro].type == "outro") --lastNonOutro;
        climax = mid(lastNonOutro) >= 0.75 ? lastNonOutro : n - 1;
    }
    if (lp.energyShape == EnergyShape::Wave) {
        climax = n >= 2 ? ((n - 1) % 2 == 1 ? n - 1 : n - 2) : 0;
    }
    std::vector<double> e(n);
    const double pc = mid(climax);
    for (std::size_t i = 0; i < n; ++i) {
        const double p = mid(i);
        switch (lp.energyShape) {
            case EnergyShape::Arch: e[i] = peakCurve(p, pc, 0.25, 0.95, 0.3); break;
            case EnergyShape::LateClimax: e[i] = p <= pc ? (p <= 0.7 * pc ? 0.3 + 0.2 * p / (0.7 * pc) : 0.5 + 0.5 * (p - 0.7 * pc) / (0.3 * pc)) : peakCurve(p, pc, 0.3, 1.0, 0.35); break;
            case EnergyShape::Build: e[i] = 0.2 + 0.75 * std::min(p, pc); break;
            case EnergyShape::Wave: e[i] = 0.4 + 0.08 * p + (i % 2 == 1 ? 0.3 : 0.0); break;
            case EnergyShape::Steady: e[i] = i == climax ? 0.62 : 0.55; break;
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        auto& s = lp.sections[i];
        s.energy = round3(std::clamp(e[i] * mm.energyScale, 0.05, 1.0));
        s.tension = round3(clamp01(0.25 + 0.5 * s.energy + mm.tension));
    }
    for (std::size_t i = 0; i < n; ++i) {
        auto& s = lp.sections[i];
        s.energyTo = (s.type == "build" && i + 1 < n) ? std::max(s.energy, lp.sections[i + 1].energy) : s.energy;
    }
    lp.sections[climax].narrativeRole = "climax";
    lp.climaxSection = climax;

    // 13. harmony per section (roman numerals with cadence goals; absolute chords in modal keys)
    const bool majorMinor = lp.key.scale == "major" || lp.key.scale == "minor";
    bool minorQuality = lp.key.scale == "minor";
    if (!majorMinor) {
        auto sc = theory::findScale(lp.key.scale);
        minorQuality = sc.ok() && std::find(sc.value().intervals.begin(), sc.value().intervals.end(), 3) != sc.value().intervals.end();
    }
    const bool flats = theory::keyPrefersFlats(lp.key.tonic, lp.key.scale);
    mgl::Document doc;
    doc.title = b.title.empty() ? preset->name + " study" : b.title.substr(0, mgl::kMaxTitleBytes);
    lp.title = *doc.title;
    doc.tempos.push_back(mgl::TempoStmt{lp.tempo, std::nullopt, {}});
    mgl::MeterStmt ms;
    ms.numerator = lp.meterNumerator;
    ms.denominator = lp.meterDenominator;
    doc.meters.push_back(ms);
    doc.key = mgl::KeySpec{theory::spellPitchClass(lp.key.tonic, flats), lp.key.scale, {}};
    std::set<std::string> harmonyNames;
    for (auto& s : lp.sections) {
        const bool eight = s.bars >= 8;
        const Template tpl = harmonyTemplate(s.narrativeRole, minorQuality, eight);
        s.harmony = upper(s.narrativeRole) + std::to_string(tpl.romans.size());
        s.cadence = majorMinor ? tpl.cadence : "";
        if (harmonyNames.insert(s.harmony).second) {
            mgl::HarmonyStmt h;
            h.name = s.harmony;
            for (const auto& r : tpl.romans) {
                mgl::HarmonyBar hb;
                if (majorMinor) {
                    hb.chords = {r};
                } else {
                    auto ch = theory::romanToChord(r, KeySignature{lp.key.tonic, minorQuality ? "minor" : "major"});
                    hb.chords = {ch.ok() ? ch.value().symbol(flats) : theory::spellPitchClass(lp.key.tonic, flats)};
                }
                h.bars.push_back(hb);
            }
            if (majorMinor) h.cadences.push_back(mgl::CadenceGoal{tpl.cadence, std::nullopt});
            doc.harmonies.push_back(h);
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        auto& s = lp.sections[i];
        mgl::SectionStmt st;
        st.name = s.name;
        st.bars = s.bars;
        st.type = s.type;
        st.energy = s.energy;
        st.tension = s.tension;
        st.harmony = s.harmony;
        if (s.energyTo != s.energy) st.energyTo = s.energyTo;
        doc.sections.push_back(st);
        const int fromBar = s.startBar + 1, toBar = s.startBar + s.bars;
        if (useSuggestion && !sug.narrative.empty())
            s.narrative = sug.narrative[i];
        else
            s.narrative = s.name + " (bars " + std::to_string(fromBar) + "-" + std::to_string(toBar) + ", " + s.narrativeRole + "): " + roleDescription(s.narrativeRole) +
                          ", energy " + fmtNumber(s.energy) + (s.cadence.empty() ? "" : ", ending in a " + s.cadence + " cadence") + ".";
    }

    // 14. seed hook theme (placeholder for the melody specialist, MG-205)
    {
        auto sc = theory::findScale(lp.key.scale).value();
        const auto& pattern = kHookPatterns[static_cast<std::size_t>(ctx.seed % kHookPatterns.size())];
        const int base = 60 + lp.key.tonic;
        mgl::ThemeStmt th;
        th.name = "HOOK";
        const int notes = std::clamp(lp.meterNumerator, 2, 8);
        for (int i = 0; i < notes; ++i) {
            const int p = std::clamp(theory::degreeToPitch(pattern[static_cast<std::size_t>(i) % pattern.size()], base, sc), 0, 127);
            th.motif.push_back(pitchName(p, flats));
            mgl::Duration d;
            d.num = 1;
            d.den = lp.meterDenominator;
            th.rhythm.push_back(d);
        }
        doc.themes.push_back(th);
    }

    // 15. ensemble
    std::map<std::string, int> nameCount, nameSeen;
    for (const auto& r : roles) ++nameCount[upper(roleName(r.role))];
    for (const auto& r : roles) {
        mgl::TrackStmt t;
        const std::string base = upper(roleName(r.role));
        t.name = base + (nameCount[base] > 1 ? std::to_string(++nameSeen[base]) : "");
        t.role = roleName(r.role);
        if (r.role == TrackRole::Lead) {
            t.theme = "HOOK";
            for (const auto& s : lp.sections)
                if (s.narrativeRole == "develop" || s.narrativeRole == "statement" || s.narrativeRole == "climax") t.sections.push_back(s.name);
        } else {
            t.engine = r.strategy;
            std::size_t muted = 0;
            for (const auto& s : lp.sections)
                if (s.energy < r.minEnergy) {
                    mgl::SectionOverride o;
                    o.section = s.name;
                    o.mute = true;
                    t.overrides.push_back(o);
                    ++muted;
                }
            if (muted == lp.sections.size()) {
                lp.notes.push_back("track " + t.name + " omitted: section energy never reaches its " + fmtNumber(r.minEnergy) + " threshold");
                continue;
            }
        }
        lp.ensemble.push_back(t.name);
        doc.tracks.push_back(t);
    }
    if (doc.tracks.empty()) return refuse("orch.lead.no_roles", "no playable role remains for this energy curve");

    mgl::snapAuthoredLeads(doc);  // MG-621 amendment 2026-12-03 (second); the HOOK lead has no engine, so a no-op today
    auto sem = mgl::validateSemantics(doc);
    if (!sem.ok()) {
        std::string first;
        for (const auto& d : sem.diagnostics)
            if (d.severity == mgl::Severity::Error) { first = d.code + ": " + d.message; break; }
        return refuse("orch.lead.invalid_plan", "internal: the generated plan failed MGL validation (" + first + ")");
    }
    lp.plan = std::move(doc);

    // 16. remaining lead constraints and notes
    if (b.form.empty()) {
        std::string v;
        for (const auto& s : lp.sections) v += (v.empty() ? "" : " ") + s.type;
        lp.leadConstraints.push_back(makeConstraint("form", ConstraintKind::Form, v, false, lead, formWhy));
    }
    {
        std::string v;
        for (const auto& s : lp.sections) v += (v.empty() ? "" : "; ") + s.name + " " + s.narrativeRole;
        lp.leadConstraints.push_back(makeConstraint("narrative", ConstraintKind::Narrative, v, false, lead,
                                                    "narrative roles by formal function (beginning, middle, end); climax at " + lp.sections[climax].name));
    }
    lp.notes.push_back("form: " + std::to_string(n) + " sections, " + std::to_string(lp.totalBars) + " bars, " + fmtNumber(lp.plannedSeconds) + " s (target " +
                       fmtNumber(lp.targetSeconds) + " s); climax " + lp.sections[climax].name);
    lp.notes.push_back("provenance: " + lp.provenance.label());
    out.plan = std::move(lp);
    return out;
}

ChangeRequest leadProposal(const LeadPlan& plan, const Snapshot& base) {
    ChangeRequest r = requestOn(base, kLeadComposerRole, ChangeKind::PlanRevision);
    r.plan = plan.plan;
    r.seed = plan.seed;
    for (const auto& c : plan.leadConstraints) r.constraintEdits.push_back({ConstraintEdit::Op::Upsert, c});
    std::string why = "lead composer plan: " + std::to_string(plan.sections.size()) + " sections, " + std::to_string(plan.totalBars) + " bars, " +
                      energyShapeName(plan.energyShape) + " energy; " + plan.provenance.label();
    if (why.size() > 2000) why.resize(2000);
    r.rationale = why;
    return r;
}

ChangeRequest briefConstraintRequest(const LeadPlan& plan, const Snapshot& base) {
    ChangeRequest r = requestOn(base, kUserAuthor, ChangeKind::ConstraintUpdate);
    for (const auto& c : plan.userConstraints) r.constraintEdits.push_back({ConstraintEdit::Op::Upsert, c});
    r.rationale = "explicit brief constraints";
    return r;
}

std::vector<ConstraintCheck> checkIntent(const mgl::Document& plan, const std::vector<IntentConstraint>& constraints, const std::string& genreId) {
    std::vector<ConstraintCheck> out;
    const double tempo = plan.tempos.empty() ? 120.0 : plan.tempos.front().bpm;
    const int num = plan.meters.empty() ? 4 : plan.meters.front().numerator;
    const int den = plan.meters.empty() ? 4 : plan.meters.front().denominator;
    int bars = 0;
    for (const auto& s : plan.sections) bars += s.bars;
    std::vector<double> e;
    for (const auto& s : plan.sections) e.push_back(s.energy.value_or(0.5));
    auto result = [&](const IntentConstraint& c, bool ok, std::string why) {
        out.push_back({c.id, ok ? CheckStatus::Satisfied : CheckStatus::Violated, std::move(why)});
    };
    for (const auto& c : constraints) {
        switch (c.kind) {
            case ConstraintKind::Tempo: {
                const double want = std::atof(c.value.c_str());
                result(c, !plan.tempos.empty() && std::abs(tempo - want) < 0.5, "plan tempo " + fmtNumber(tempo) + " BPM, constraint " + c.value + " BPM");
                break;
            }
            case ConstraintKind::Key: {
                const auto sp = c.value.find(' ');
                const auto wantPc = theory::pitchClassFromName(c.value.substr(0, sp));
                const std::string wantMode = sp == std::string::npos ? "" : lower(c.value.substr(sp + 1));
                bool ok = false;
                std::string have = "no key";
                if (plan.key) {
                    auto pc = theory::pitchClassFromName(plan.key->tonic);
                    have = plan.key->tonic + " " + plan.key->mode;
                    ok = pc.ok() && wantPc.ok() && pc.value() == wantPc.value() && lower(plan.key->mode) == wantMode;
                }
                result(c, ok, "plan key " + have + ", constraint " + c.value);
                break;
            }
            case ConstraintKind::Meter: {
                const std::string have = std::to_string(num) + "/" + std::to_string(den);
                result(c, have == c.value, "plan meter " + have + ", constraint " + c.value);
                break;
            }
            case ConstraintKind::Duration: {
                const double want = std::atof(c.value.c_str());
                const double qpb = num * 4.0 / den;
                const double have = bars * qpb * 60.0 / tempo;
                const double tol = std::max(0.05 * want, 4 * qpb * 60.0 / tempo);
                result(c, std::abs(have - want) <= tol + 1e-9,
                       "plan " + std::to_string(bars) + " bars = " + fmtNumber(have) + " s, constraint " + c.value + " s (tolerance " + fmtNumber(tol) + " s)");
                break;
            }
            case ConstraintKind::Genre:
                if (genreId.empty())
                    out.push_back({c.id, CheckStatus::Recorded, "genre '" + c.value + "' recorded (the MGL plan does not store a genre)"});
                else
                    result(c, genreId == c.value, "plan genre profile '" + genreId + "', constraint '" + c.value + "'");
                break;
            case ConstraintKind::Form: {
                std::istringstream in(c.value);
                std::vector<std::string> want;
                for (std::string w; in >> w;) want.push_back(w);
                std::size_t k = 0;
                std::string have;
                for (const auto& s : plan.sections) {
                    const std::string t = s.type.value_or("");
                    have += (have.empty() ? "" : " ") + t;
                    if (k < want.size() && t == want[k]) ++k;
                }
                result(c, k == want.size(), "plan form '" + have + "', required in order: '" + c.value + "'");
                break;
            }
            case ConstraintKind::Energy: {
                auto shape = energyShapeFromName(c.value);
                if (!shape || e.empty()) {
                    out.push_back({c.id, CheckStatus::Recorded, "energy constraint '" + c.value + "' recorded"});
                    break;
                }
                bool ok = true;
                std::string why;
                if (*shape == EnergyShape::Arch || *shape == EnergyShape::LateClimax) {
                    const auto mx = *std::max_element(e.begin(), e.end());
                    const std::size_t first = static_cast<std::size_t>(std::find(e.begin(), e.end(), mx) - e.begin());
                    for (std::size_t i = 1; i <= first; ++i) ok = ok && e[i] >= e[i - 1];
                    for (std::size_t i = first + 1; i < e.size(); ++i) ok = ok && e[i] <= e[i - 1];
                    std::size_t last = first;
                    for (std::size_t i = 0; i < e.size(); ++i)
                        if (e[i] == mx) last = i;
                    int start = 0;
                    for (std::size_t i = 0; i < last; ++i) start += plan.sections[i].bars;
                    const double pos = bars > 0 ? (start + plan.sections[last].bars / 2.0) / bars : 0.0;
                    if (*shape == EnergyShape::LateClimax) ok = ok && pos >= 0.75;
                    why = "energy rises to a single peak at " + fmtNumber(pos * 100) + "% and falls after it";
                } else if (*shape == EnergyShape::Build) {
                    for (std::size_t i = 1; i < e.size(); ++i) ok = ok && e[i] >= e[i - 1];
                    why = "section energy never decreases";
                } else if (*shape == EnergyShape::Steady) {
                    const double r = *std::max_element(e.begin(), e.end()) - *std::min_element(e.begin(), e.end());
                    ok = r <= 0.15 + 1e-9;
                    why = "energy range " + fmtNumber(r) + " (at most 0.15)";
                } else {
                    for (std::size_t i = 2; i < e.size(); ++i) ok = ok && (e[i] - e[i - 1]) * (e[i - 1] - e[i - 2]) < 0;
                    why = "energy alternates between consecutive sections";
                }
                result(c, ok, (ok ? "" : "not satisfied: ") + why);
                break;
            }
            case ConstraintKind::Exclude: {
                bool present = false;
                for (const auto& t : plan.tracks)
                    if (t.role && lower(*t.role) == lower(c.value)) present = true;
                result(c, !present, present ? "a track with role '" + c.value + "' is present" : "no track with role '" + c.value + "'");
                break;
            }
            case ConstraintKind::Mood:
                out.push_back({c.id, CheckStatus::Recorded, moodMappingText(c.value)});
                break;
            default:
                out.push_back({c.id, CheckStatus::Recorded, constraintKindName(c.kind) + " constraint recorded: " + c.value});
                break;
        }
    }
    return out;
}

}  // namespace mg::orch
