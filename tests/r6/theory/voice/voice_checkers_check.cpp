// MG-742 (R6-216) core.r6_theory_voice_checkers (spec US1, US3; SC-001, SC-002, SC-005). Written from the frozen theory
// definitions, the MG-728 contract contracts/reference-cli.md and the MG-742 spec only (independence rule B5).
//   1. worked examples of definitions sections 3-10: the vl.* findings multiset equals `expected` exactly;
//   2. development-split rule passages of the eight vl.* rules: shared exact-multiset scoring per scored rule, no
//      finding of an `expected_absent` rule without `expected` entries, rule-level not-applicable dict equal to
//      `rules_not_applicable` restricted to vl.*; cadence passages: no finding of their vl.* `expected_absent` rules;
//      the product-side known-label-defects list is the only allowed mismatch;
//   3. schema of every finding (definitions section 15, evidence keys of the contract plus reading/preprocess/scope/
//      kind/reading_d1/possible_appoggiatura); pop passages: spacing, crossing and leading tone are observations;
//   4. refusals (theory.voice_not_monophonic, theory.notes_invalid per field) and input scope (input_out_of_scope);
//   5. product-side micro-cases built from the definitions text (FR-017) and song-adapter cases;
//   6. oracle: the MG-728 reference `check` command as a black box (python -I), compared by the shared rule;
//      without --python/--reference the test prints oracle=skipped and fails; MG-1050: --oracle <exe> runs the native
//      theory oracle (mg_oracle_theory `check <notes> --definitions 1`) instead (kind=native; it wins when both are
//      given; a missing or failing native oracle fails the test with `oracle error: <path>: <reason>`);
//   7. independence scan (a proxy): product and test sources name no reference path;
//   8. determinism.
// Usage: r6_theory_voice_checkers_check <dev fixture dir> <source root> [--oracle <exe> | --python <exe> --reference <script>]
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;
using namespace mg::theory;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool isVl(const std::string& r) { return r.rfind("vl.", 0) == 0; }

// Matching key (definitions section 15): rule_id, subtype, voices, tick.
std::string keyOf(const std::string& rule, const std::string& subtype, const std::vector<std::string>& voices, Tick tick) {
    std::string k = rule + "|" + subtype + "|";
    for (const auto& v : voices) k += v + ",";
    return k + "|" + std::to_string(tick);
}
std::string keyOf(const Finding& f) { return keyOf(f.ruleId, f.subtype.value_or(""), f.voices, f.tick); }
std::string keyOfJson(const Json& f) {
    std::vector<std::string> v;
    for (const auto& x : f["voices"].asArray()) v.push_back(x.asString());
    return keyOf(f["rule_id"].asString(), f["subtype"].isString() ? f["subtype"].asString() : "", v, f["tick"].asInt());
}
std::string ruleOfKey(const std::string& k) { return k.substr(0, k.find('|')); }

using Multiset = std::multiset<std::string>;
std::string show(const Multiset& m) {
    std::string s = "{";
    for (const auto& x : m) s += " " + x;
    return s + " }";
}
Multiset onlyRule(const Multiset& m, const std::string& rule) {
    Multiset out;
    for (const auto& x : m) if (ruleOfKey(x) == rule) out.insert(x);
    return out;
}

// Product-side known-label-defects list (FR-004a): passage id -> deciding definitions sentence. Empty: no label
// contradicted the definitions.
const std::map<std::string, std::string> kLabelDefects = {};

const std::map<std::string, std::set<std::string>> kEvidenceKeys = {
    {"vl.parallel_fifths", {"from", "to", "intervals_semitones", "motion"}},
    {"vl.parallel_octaves_unisons", {"from", "to", "intervals_semitones", "motion"}},
    {"vl.hidden_outer", {"from", "to", "intervals_semitones", "motion", "motions"}},
    {"vl.voice_crossing", {"run", "pitches_first", "pitches_last", "reading_d1"}},
    {"vl.spacing_upper", {"run", "pitches_first", "pitches_last"}},
    {"vl.range", {"pitch", "low", "high"}},
    {"vl.unresolved_leading_tone", {"key", "pitch", "resolution", "chords", "possible_appoggiatura"}},
    {"vl.unresolved_seventh", {"key", "pitch", "resolution", "chords", "possible_appoggiatura"}}};

void schemaCheck(const std::string& id, const Finding& f, const std::string& texture) {
    const Json j = findingToJson(f);
    const std::set<std::string> fields = {"schema", "rule_id", "subtype", "definitions_sha256", "tracks", "voices", "bar",
                                          "beat", "tick", "severity", "evidence", "label_source"};
    for (const auto& k : fields) EXPECT(j.contains(k), id + ": finding field missing " + k);
    EXPECT(j.asObject().size() == fields.size(), id + ": finding has extra fields");
    EXPECT(j["schema"].asString() == "mg.theory.finding/1", id + ": schema");
    EXPECT(j["definitions_sha256"].asString() == "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8", id + ": hash");
    EXPECT(j["label_source"].asString() == "checker", id + ": label_source");
    EXPECT(j["tracks"].isArray() && j["voices"].isArray() && j["bar"].isInt() && j["beat"].isNumber() && j["tick"].isInt(), id + ": types");
    EXPECT(j["tracks"].size() == j["voices"].size(), id + ": tracks/voices size");
    EXPECT(j["severity"].asString() == "warning" || j["severity"].asString() == "info", id + ": severity");
    EXPECT(j["subtype"].isNull() || j["subtype"].isString(), id + ": subtype type");
    const Tick fromBarBeat = (j["bar"].asInt() - 1) * 1920 + static_cast<Tick>((j["beat"].asDouble() - 1.0) * 480.0 + 0.5);
    EXPECT(fromBarBeat == f.tick, id + ": tick does not follow bar/beat");
    std::set<std::string> allowed = kEvidenceKeys.count(f.ruleId) ? kEvidenceKeys.at(f.ruleId) : std::set<std::string>{};
    allowed.insert({"reading", "preprocess", "scope", "kind"});
    for (const auto& [k, v] : j["evidence"].asObject()) EXPECT(allowed.count(k) > 0, id + ": unexpected evidence key " + k);
    for (const auto& k : allowed) EXPECT(j["evidence"].contains(k), id + ": evidence key missing " + k + " (" + f.ruleId + ")");
    EXPECT(j["evidence"]["reading"].asString() == "definitions" && j["evidence"]["preprocess"].asString() == "none", id + ": reading/preprocess");
    const bool convention = texture == "pop" && (f.ruleId == "vl.spacing_upper" || f.ruleId == "vl.voice_crossing" ||
                                                 f.ruleId == "vl.unresolved_leading_tone");
    EXPECT(j["evidence"]["scope"].asString() == (convention ? "convention" : "sourced"), id + ": scope");
    EXPECT(j["evidence"]["kind"].asString() == (convention ? "observation" : "verdict"), id + ": kind");
    if (f.ruleId == "vl.voice_crossing") EXPECT(j["evidence"]["reading_d1"].asString() == "onset_count", id + ": reading_d1");
}

std::map<std::string, std::string> ruleNaDict(const VoiceCheckReport& r) {
    std::map<std::string, std::string> d;
    for (const auto& n : r.notApplicable) if (!n.tick && isVl(n.ruleId)) d[n.ruleId] = n.reason;
    return d;
}

// ---- oracle ----
struct OracleResult {
    bool ran = false;
    int exit = 0;
    std::string err;
    Json json;
};

OracleResult runReference(const std::string& python, const std::string& script, const std::string& native,
                          const fs::path& notes) {
    OracleResult r;
    // MG-1050: the native oracle takes the same `check` command (definitions 1, the reference's default).
    const std::vector<std::string> args = native.empty()
        ? std::vector<std::string>{"-I", script, "check", notes.string()}
        : std::vector<std::string>{"check", notes.string(), "--definitions", "1"};
    // C46a-1: one argument vector through the platform seam (cmd and sh quoting, exit code decoded on POSIX).
    const auto res = mg::platform::runCommand(native.empty() ? python : native, args);
    if (res.exitCode == -1) { r.exit = -1; return r; }
    r.exit = res.exitCode;
    r.err = res.err;
    r.ran = true;
    if (r.exit == 0) {
        auto j = Json::parse(res.out);
        if (j.ok()) r.json = j.value();
        else r.exit = -2;
    }
    return r;
}

// ---- passage builders for micro-cases ----
struct V {
    std::string name;
    std::vector<VoiceNote> notes;
};
VoicedPassage passage(const std::vector<V>& voices, std::vector<ChordSpan> chords = {}, bool withKey = true, bool minor = false,
                      std::string texture = "chorale") {
    VoicedPassage p;
    p.passageId = "micro";
    p.texture = std::move(texture);
    int i = 0;
    for (const auto& v : voices) {
        PassageVoice pv;
        pv.name = v.name;
        pv.track = i++;
        pv.notes = v.notes;
        p.voices.push_back(pv);
    }
    if (withKey) p.keys.push_back({0, PassageKey{0, minor}});
    p.chords = std::move(chords);
    return p;
}
ChordSpan span(Tick t, Tick d, const std::string& roman, int root, std::vector<int> pcs, std::optional<int> seventh = std::nullopt) {
    return ChordSpan{t, d, roman, root, std::move(pcs), seventh};
}
const std::vector<int> kV = {7, 11, 2}, kV7 = {7, 11, 2, 5}, kI = {0, 4, 7}, kIV = {5, 9, 0}, kii7 = {2, 5, 9, 0};

VoiceCheckReport check(const VoicedPassage& p, std::vector<std::string> rules = {}) {
    auto r = checkVoiceLeading(p, VoiceCheckOptions{std::move(rules)});
    if (!r.ok()) {
        fail("micro-case refused: " + r.error().code + " " + r.error().message);
        return {};
    }
    return r.value();
}
std::size_t count(const VoiceCheckReport& r, const std::string& rule) {
    return static_cast<std::size_t>(std::count_if(r.findings.begin(), r.findings.end(), [&](const Finding& f) { return f.ruleId == rule; }));
}
bool hasNa(const VoiceCheckReport& r, const std::string& rule, std::optional<Tick> tick, const std::string& reason) {
    return std::any_of(r.notApplicable.begin(), r.notApplicable.end(),
                       [&](const NotApplicable& n) { return n.ruleId == rule && n.tick == tick && n.reason == reason; });
}

void microCases() {
    const std::vector<std::string> tendency = {"vl.unresolved_leading_tone", "vl.unresolved_seventh"};
    // Closed window: resolution at tc + 480 is resolved; at tc + 520 (the next 40-tick grid point after tc + 480;
    // tc + 481 is off the input grid) the leading tone is held through the window: finding with resolution none.
    {
        auto p = passage({{"S", {{0, 1440, 71}, {1440, 480, 72}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "I", 0, kI)});
        EXPECT(count(check(p, tendency), "vl.unresolved_leading_tone") == 0, "micro window: resolution at tc + 480 is resolved");
        auto q = passage({{"S", {{0, 1480, 71}, {1480, 440, 72}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "I", 0, kI)});
        auto r = check(q, tendency);
        EXPECT(count(r, "vl.unresolved_leading_tone") == 1, "micro window: held past tc + 480 is a finding");
        if (!r.findings.empty()) EXPECT(r.findings[0].evidence["resolution"].isNull(), "micro window: resolution none");
    }
    // Bass at span onset with merged V7 spans: V7 (root position) | V7 (D in the bass later) -> I6: the merged span's
    // bass is G, so the rising seventh F4 -> G4 is not the V4/3 -> I6 exception: finding. With D in the bass at the
    // onset it is the exception: no finding.
    {
        auto p = passage({{"S", {{0, 960, 65}, {960, 960, 67}}}, {"B", {{0, 480, 43}, {480, 480, 50}, {960, 960, 52}}}},
                         {span(0, 480, "V7", 7, kV7, 5), span(480, 480, "V7", 7, kV7, 5), span(960, 960, "I", 0, kI)});
        auto r = check(p, tendency);
        EXPECT(count(r, "vl.unresolved_seventh") == 1 && !r.findings.empty() && r.findings[0].tick == 0,
               "micro merged V7: bass at the merged onset decides (finding at 0)");
        auto q = passage({{"S", {{0, 960, 65}, {960, 960, 67}}}, {"B", {{0, 960, 50}, {960, 960, 52}}}},
                         {span(0, 480, "V7", 7, kV7, 5), span(480, 480, "V7", 7, kV7, 5), span(960, 960, "I", 0, kI)});
        EXPECT(count(check(q, tendency), "vl.unresolved_seventh") == 0, "micro V4/3 -> I6 rising seventh: no finding");
    }
    // Span merge V | V | I: the leading tone struck in the first V span is checked at the change of function.
    {
        auto p = passage({{"S", {{0, 960, 71}, {960, 960, 69}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                         {span(0, 480, "V", 7, kV), span(480, 480, "V", 7, kV), span(960, 960, "I", 0, kI)});
        auto r = check(p, tendency);
        EXPECT(count(r, "vl.unresolved_leading_tone") == 1 && !r.findings.empty() && r.findings[0].tick == 0,
               "micro merge V|V|I: finding at 0");
    }
    // Chord-map gap: unknown_chord at both boundaries, per rule.
    {
        auto p = passage({{"S", {{0, 1920, 67}}}, {"B", {{0, 1920, 48}}}}, {span(0, 960, "V", 7, kV), span(1440, 480, "I", 0, kI)});
        auto r = check(p, tendency);
        for (const auto& rule : tendency)
            for (Tick t : {Tick(960), Tick(1440)})
                EXPECT(hasNa(r, rule, t, "unknown_chord"), "micro gap: unknown_chord " + rule + " at " + std::to_string(t));
        auto q = passage({{"S", {{0, 1920, 67}}}, {"B", {{0, 1920, 48}}}}, {span(0, 960, "V/V", 2, {2, 6, 9}), span(960, 960, "V", 7, kV)});
        EXPECT(hasNa(check(q, tendency), "vl.unresolved_leading_tone", Tick(960), "unknown_chord"), "micro applied chord: unknown_chord");
    }
    // Crossing runs over E(i, j): U and M inverted at their onset 0 only; L's onset at 480 is not an element of
    // E(U, M), so the run has length 1: no finding (a global onset grid would give 2).
    {
        auto p = passage({{"U", {{0, 960, 60}, {960, 960, 72}}}, {"M", {{0, 960, 64}, {960, 960, 65}}},
                          {"L", {{0, 480, 48}, {480, 480, 50}, {960, 960, 48}}}});
        EXPECT(count(check(p, {"vl.voice_crossing"}), "vl.voice_crossing") == 0, "micro crossing runs over E(i, j)");
        auto q = passage({{"U", {{0, 480, 60}, {480, 480, 59}, {960, 960, 72}}}, {"M", {{0, 960, 64}, {960, 960, 65}}},
                          {"L", {{0, 1920, 48}}}});
        EXPECT(count(check(q, {"vl.voice_crossing"}), "vl.voice_crossing") == 1, "micro crossing: two inverted onsets of the pair");
    }
    // Inner-voice exception is not for the bass; it is for an inner voice into I.
    {
        auto p = passage({{"S", {{0, 960, 74}, {960, 960, 72}}}, {"B", {{0, 960, 47}, {960, 960, 43}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "I", 0, kI)});
        EXPECT(count(check(p, tendency), "vl.unresolved_leading_tone") == 1, "micro bass leading tone down a third: finding");
        auto q = passage({{"S", {{0, 960, 74}, {960, 960, 72}}}, {"A", {{0, 960, 59}, {960, 960, 55}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "I", 0, kI)});
        EXPECT(count(check(q, tendency), "vl.unresolved_leading_tone") == 0, "micro inner leading tone down to degree 5: exception");
    }
    // Octave shift in a chorale inner pair, +12/+24.
    {
        auto p = passage({{"S", {{0, 960, 79}, {960, 960, 96}}}, {"A", {{0, 960, 67}, {960, 960, 91}}},
                          {"T", {{0, 960, 60}, {960, 960, 72}}}, {"B", {{0, 1920, 36}}}});
        auto r = check(p, {"vl.parallel_fifths", "vl.parallel_octaves_unisons"});
        bool innerPair = false;
        for (const auto& f : r.findings) innerPair |= f.voices == std::vector<std::string>{"A", "T"};
        EXPECT(!innerPair, "micro octave shift +24/+12 in the inner pair A-T: no parallel");
    }
    // no_chord_map takes precedence over no_key.
    {
        auto r = check(passage({{"S", {{0, 960, 71}}}, {"B", {{0, 960, 43}}}}, {}, false));
        EXPECT(ruleNaDict(r)["vl.unresolved_leading_tone"] == "no_chord_map" && ruleNaDict(r)["vl.unresolved_seventh"] == "no_chord_map",
               "micro no_chord_map over no_key");
        auto q = check(passage({{"S", {{0, 960, 71}}}, {"B", {{0, 960, 43}}}}, {span(0, 960, "V", 7, kV)}, false));
        EXPECT(ruleNaDict(q)["vl.unresolved_leading_tone"] == "no_key", "micro no_key with a chord map");
    }
    // P-RD1: a prepared seventh (IV -> ii7 -> V, alto tied from IV) and a leading tone tied across V -> V7 into I are not
    // checked (only a note with onset in the ending span is): no finding.
    {
        auto p = passage({{"S", {{0, 1920, 69}, {1920, 960, 71}}}, {"A", {{0, 1920, 60}, {1920, 960, 62}}},
                          {"B", {{0, 960, 41}, {960, 960, 50}, {1920, 960, 43}}}},
                         {span(0, 960, "IV", 5, kIV), span(960, 960, "ii7", 2, kii7, 0), span(1920, 960, "V", 7, kV)});
        EXPECT(count(check(p, tendency), "vl.unresolved_seventh") == 0, "micro P-RD1 prepared seventh: no finding");
        auto q = passage({{"S", {{0, 1920, 71}, {1920, 960, 69}}}, {"A", {{0, 960, 62}, {960, 960, 65}, {1920, 960, 64}}},
                          {"B", {{0, 1920, 43}, {1920, 960, 48}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "V7", 7, kV7, 5), span(1920, 960, "I", 0, kI)});
        EXPECT(count(check(q, tendency), "vl.unresolved_leading_tone") == 0, "micro P-RD1 tied leading tone: no finding");
    }
    // An appoggiatura at the change of function: finding flagged possible_appoggiatura.
    {
        auto p = passage({{"S", {{0, 960, 71}, {960, 480, 74}, {1440, 480, 72}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                         {span(0, 960, "V", 7, kV), span(960, 960, "I", 0, kI)});
        auto r = check(p, tendency);
        EXPECT(count(r, "vl.unresolved_leading_tone") == 1 && !r.findings.empty() && r.findings[0].evidence["possible_appoggiatura"].asBool(),
               "micro appoggiatura: possible_appoggiatura true");
    }
    // checkFirstSpecies unit cases (filtered by rule parallel-perfect at index 1).
    {
        auto par = [](int u1, int l1, int u2, int l2) {
            auto v = checkFirstSpecies({l1, l2}, {u1, u2}, CounterpointOptions{true, 0, 0, 127});
            return std::any_of(v.begin(), v.end(), [](const CounterpointViolation& x) { return x.index == 1 && x.rule == "parallel-perfect"; });
        };
        EXPECT(par(74, 67, 76, 69), "checkFirstSpecies 3a");
        EXPECT(par(69, 62, 83, 64), "checkFirstSpecies 3b");
        EXPECT(!par(69, 62, 76, 57), "checkFirstSpecies 3b contrary");
        EXPECT(par(67, 60, 69, 76), "checkFirstSpecies 3c crossed");
        EXPECT(par(74, 67, 86, 79), "checkFirstSpecies 3d (octave shift removed by the checker)");
        EXPECT(par(72, 60, 74, 62), "checkFirstSpecies 4a");
        EXPECT(par(64, 64, 79, 67), "checkFirstSpecies 4b");
        auto p3d = passage({{"U", {{0, 960, 74}, {960, 960, 86}}}, {"L", {{0, 960, 67}, {960, 960, 79}}}}, {}, true, false, "two_voice");
        EXPECT(count(check(p3d), "vl.parallel_fifths") == 0, "3d octave shift: no finding");
    }
}

void songAdapterCases() {
    Composition c;
    c.key = {0, "major"};
    auto mk = [&](const std::string& name, TrackRole role, std::vector<std::pair<Tick, int>> notes) {
        Track t;
        t.name = name;
        t.role = role;
        for (const auto& [s, p] : notes) t.notes.push_back(Note{c.allocateId(), s, 960, p, 90});
        return t;
    };
    c.tracks = {mk("DRUMS", TrackRole::Drums, {{0, 36}}), mk("BASS", TrackRole::Bass, {{0, 43}, {960, 48}}),
                mk("KEYS", TrackRole::Piano, {{0, 62}, {960, 64}}), mk("LEAD", TrackRole::Lead, {{0, 71}, {960, 69}})};
    c.chords = {{0, 960, "G7", "", 7, {7, 11, 2, 5}, -1, false}, {960, 960, "C", "", 0, {0, 4, 7}, -1, false}};
    auto p = voicedPassageFromComposition(c);
    if (!p.ok()) return fail("song adapter refused");
    std::vector<std::string> names;
    for (const auto& v : p.value().voices) names.push_back(v.name);
    EXPECT((names == std::vector<std::string>{"LEAD", "KEYS", "BASS"}), "song adapter register order without drums");
    EXPECT(p.value().voices[0].track == 3 && p.value().voices[2].track == 1, "song adapter tracks are composition indexes");
    EXPECT(p.value().chords.size() == 2 && p.value().chords[0].roman == "V7" && p.value().chords[1].roman == "I",
           "song adapter chord symbols to romans (G7 -> V7, C -> I)");
    EXPECT(p.value().chords[0].seventhPc == 5, "song adapter seventh pitch class");
    auto r = checkVoiceLeading(p.value());
    if (r.ok()) {
        EXPECT(count(r.value(), "vl.unresolved_leading_tone") == 1, "song adapter: unresolved leading tone found in LEAD");
        for (const auto& f : r.value().findings) {
            EXPECT(f.bar == 1, "song adapter bar counts from 1");
            if (f.ruleId == "vl.unresolved_leading_tone") EXPECT(f.voices[0] == "LEAD" && f.tracks[0] == 3, "song adapter LT voice/track");
        }
    } else {
        fail("song adapter check refused");
    }
    auto sub = voicedPassageFromComposition(c, {3, 1});
    EXPECT(sub.ok() && sub.value().voices.size() == 2 && sub.value().voices[1].name == "BASS", "song adapter trackOrder subset");
    EXPECT(!voicedPassageFromComposition(c, {7}).ok() && voicedPassageFromComposition(c, {7}).error().code == "theory.notes_invalid",
           "song adapter unknown index refused");
    EXPECT(!voicedPassageFromComposition(c, {0}).ok(), "song adapter drum index refused");
    Composition k = c;
    k.keyChanges.push_back({1, KeySignature{7, "major"}});
    k.chords = {{0, 1920, "G", "", 7, {7, 11, 2}, -1, false}, {1920, 1920, "C", "", 0, {0, 4, 7}, -1, false}};
    for (auto& t : k.tracks) for (auto& n : t.notes) n.duration = 1920, n.start *= 2;
    auto kr = checkVoiceLeading(voicedPassageFromComposition(k).value());
    EXPECT(kr.ok() && hasNa(kr.value(), "vl.unresolved_leading_tone", Tick(1920), "key_change"), "song adapter key change -> key_change");
    Composition nd = c;
    nd.keyDeclared = false;
    auto nr = checkVoiceLeading(voicedPassageFromComposition(nd).value());
    EXPECT(nr.ok() && ruleNaDict(nr.value())["vl.unresolved_leading_tone"] == "no_key", "song adapter default-only key -> no_key");
    Composition dup = c;
    dup.tracks[2].name = "LEAD";
    auto dp = voicedPassageFromComposition(dup).value();
    std::set<std::string> dn;
    for (const auto& v : dp.voices) dn.insert(v.name);
    EXPECT(dn.count("LEAD#3") && dn.count("LEAD#2"), "song adapter duplicate names -> <name>#<track>");
    Composition poly = c;
    poly.tracks[2].notes.push_back(Note{poly.allocateId(), 0, 960, 55, 90});
    auto pr = checkVoiceLeading(voicedPassageFromComposition(poly).value());
    EXPECT(!pr.ok() && pr.error().code == "theory.voice_not_monophonic" && pr.error().message.find("KEYS") != std::string::npos,
           "song adapter polyphonic track refused");
}

void refusalsAndScope(const fs::path& dev) {
    const std::string base = readText(dev / "we-3a.notes.json");
    const std::string withChords = readText(dev / "we-9b.notes.json");
    auto mutate = [&](const std::string& text, const std::function<void(Json&)>& f) {
        Json j = Json::parse(text).value();
        f(j);
        return voicedPassageFromNotes(Json::parse(j.dump()).value());
    };
    struct M { const char* name; bool chords; std::function<void(Json&)> f; };
    const std::vector<M> ms = {
        {"schema", false, [](Json& j) { j["schema"] = "x"; }},
        {"ppq", false, [](Json& j) { j["ppq"] = 960; }},
        {"meter", false, [](Json& j) { j["meter"] = Json(JsonArray{Json(3), Json(4)}); }},
        {"no voice", false, [](Json& j) { j["voices"] = Json::array(); }},
        {"mistyped name", false, [](Json& j) { j["voices"].mutArray()[0]["name"] = 5; }},
        {"tick < 0", false, [](Json& j) { j["voices"].mutArray()[0]["notes"].mutArray()[0]["tick"] = -1; }},
        {"dur <= 0", false, [](Json& j) { j["voices"].mutArray()[0]["notes"].mutArray()[0]["dur"] = 0; }},
        {"pitch > 127", false, [](Json& j) { j["voices"].mutArray()[0]["notes"].mutArray()[0]["pitch"] = 128; }},
        {"overlap", false, [](Json& j) { j["voices"].mutArray()[0]["notes"].mutArray()[1]["tick"] = 0; }},
        {"duplicate name", false, [](Json& j) { j["voices"].mutArray()[1]["name"] = j["voices"].asArray()[0]["name"].asString(); }},
        {"range", false, [](Json& j) { j["voices"].mutArray()[0]["range"] = Json(JsonArray{Json(80), Json(60)}); }},
        {"rank", false, [](Json& j) { j["voices"].mutArray()[0]["rank"] = 1; }},
        {"chords overlap", true, [](Json& j) { j["chords"].mutArray()[1]["tick"] = 0; }},
        {"phrase end", true, [](Json& j) { j["phrase_ends"] = Json(JsonArray{Json(100)}); }},
        {"key mode", true, [](Json& j) { j["key"]["mode"] = "dorian"; }},
    };
    for (const auto& m : ms) {
        auto r = mutate(m.chords ? withChords : base, m.f);
        EXPECT(!r.ok() && r.error().code == "theory.notes_invalid", std::string("refusal not theory.notes_invalid: ") + m.name);
    }
    auto ok = voicedPassageFromNotes(Json::parse(base).value());
    if (!ok.ok()) return fail("we-3a does not load");
    // Overlapping voice.
    {
        auto p = ok.value();
        p.voices[0].notes.push_back({100, 960, 70});
        std::sort(p.voices[0].notes.begin(), p.voices[0].notes.end(), [](const VoiceNote& a, const VoiceNote& b) { return a.onset < b.onset; });
        auto r = checkVoiceLeading(p);
        EXPECT(!r.ok() && r.error().code == "theory.voice_not_monophonic" && r.error().message.find(p.voices[0].name) != std::string::npos,
               "overlapping voice: theory.voice_not_monophonic naming the voice");
    }
    // Input scope.
    struct S { const char* cause; std::function<void(VoicedPassage&)> f; };
    const std::vector<S> scopes = {
        {"meter", [](VoicedPassage& p) { p.meter = {MeterAt{0, 3, 4}}; }},
        {"ppq", [](VoicedPassage& p) { p.ppq = 960; }},
        {"off_grid", [](VoicedPassage& p) { p.voices[0].notes.back().onset += 5; p.voices[0].notes.back().duration -= 5; }},
        {"short_gap", [](VoicedPassage& p) { p.voices[0].notes.front().duration -= 40; }},
    };
    for (const auto& s : scopes) {
        auto p = ok.value();
        s.f(p);
        auto r = checkVoiceLeading(p);
        if (!r.ok()) { fail(std::string("scope case refused: ") + s.cause); continue; }
        for (const auto& rule : voiceRuleIds()) {
            bool found = false;
            for (const auto& n : r.value().notApplicable)
                found |= n.ruleId == rule && !n.tick && n.reason == "input_out_of_scope" && n.cause == s.cause;
            EXPECT(found == (rule != "vl.range"), std::string("scope ") + s.cause + " for " + rule);
        }
        for (const auto& f : r.value().findings) EXPECT(f.ruleId == "vl.range", std::string("scope ") + s.cause + ": timing finding reported");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_voice_checkers_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_theory_voice_checkers_check <dev dir> <source root> [--oracle <exe> | --python <exe> --reference <script>]\n");
        return 2;
    }
    const fs::path dev = argv[1], root = argv[2];
    std::string python, script, native;
    for (int i = 3; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--python") python = argv[i + 1];
        if (std::string(argv[i]) == "--reference") script = argv[i + 1];
        if (std::string(argv[i]) == "--oracle") native = argv[i + 1];
    }
    if (!native.empty() && !fs::exists(native)) {
        std::printf("r6_theory_voice_checkers_check: oracle error: %s: not found\n", native.c_str());
        return 1;
    }
    const bool oracle = !native.empty() || (!python.empty() && !script.empty() && fs::exists(script));
    const char* oracleKind = native.empty() ? "python" : "native";

    struct Item { std::string id, kind, texture; Json label; fs::path notes; };
    std::vector<Item> items;
    for (const auto& e : fs::directory_iterator(dev)) {
        const std::string n = e.path().filename().string();
        if (n.size() < 11 || n.compare(n.size() - 11, 11, ".label.json") != 0) continue;
        auto lab = Json::parse(readText(e.path()));
        if (!lab.ok()) { fail("label does not parse: " + n); continue; }
        const Json& l = lab.value();
        const std::string id = l["passage_id"].asString();
        std::string kind;
        if (l["kind"].asString() == "worked_example") {
            int sec = 0;
            if (id.rfind("we-", 0) == 0) sec = std::atoi(id.c_str() + 3);
            if (sec >= 3 && sec <= 10) kind = "worked";
        } else if (l["kind"].asString() == "rule") {
            const std::string plant = l["construction"]["plant"]["rule"].asString();
            kind = isVl(plant) ? "rule" : (plant == "cad.type" ? "cadence" : "");
        }
        if (kind.empty()) continue;
        items.push_back({id, kind, l["texture"].asString(), l, dev / l["files"]["notes"].asString()});
    }
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.id < b.id; });

    std::size_t nFindings = 0, labelDefects = 0, oracleDefects = 0, oracleCompared = 0;
    std::map<std::string, std::size_t> perKind;
    for (const auto& it : items) {
        ++perKind[it.kind];
        auto nl = Json::parse(readText(it.notes));
        if (!nl.ok()) { fail(it.id + ": notes do not parse"); continue; }
        auto vp = voicedPassageFromNotes(nl.value(), it.texture);
        if (!vp.ok()) { fail(it.id + ": refused " + vp.error().message); continue; }
        auto rep = checkVoiceLeading(vp.value());
        if (!rep.ok()) { fail(it.id + ": check refused " + rep.error().message); continue; }
        const auto& r = rep.value();
        auto again = checkVoiceLeading(vp.value());
        EXPECT(again.ok() && reportToJson(again.value()).dump() == reportToJson(r).dump(), it.id + ": not deterministic");
        nFindings += r.findings.size();
        for (const auto& f : r.findings) schemaCheck(it.id, f, it.texture);

        Multiset got, want;
        for (const auto& f : r.findings) got.insert(keyOf(f));
        for (const auto& f : it.label["expected"].asArray())
            if (isVl(f["rule_id"].asString())) want.insert(keyOfJson(f));
        std::set<std::string> expectedRules;
        for (const auto& w : want) expectedRules.insert(ruleOfKey(w));
        std::vector<std::string> mismatch;
        if (it.kind == "worked") {
            if (got != want) mismatch.push_back("findings " + show(got) + " expected " + show(want));
        } else {
            if (it.kind == "rule")
                for (const auto& rule : expectedRules)
                    if (onlyRule(got, rule) != onlyRule(want, rule))
                        mismatch.push_back(rule + ": " + show(onlyRule(got, rule)) + " expected " + show(onlyRule(want, rule)));
            for (const auto& a : it.label["expected_absent"].asArray()) {
                const std::string rule = a.asString();
                if (!isVl(rule) || expectedRules.count(rule)) continue;
                if (!onlyRule(got, rule).empty()) mismatch.push_back(rule + " expected absent: " + show(onlyRule(got, rule)));
            }
            if (it.kind == "rule") {
                std::map<std::string, std::string> wantNa;
                for (const auto& [k, v] : it.label["rules_not_applicable"].asObject()) if (isVl(k)) wantNa[k] = v.asString();
                if (ruleNaDict(r) != wantNa) mismatch.push_back("rule-level not-applicable dict differs");
            }
        }
        if (!mismatch.empty()) {
            if (kLabelDefects.count(it.id)) ++labelDefects;
            else for (const auto& m : mismatch) fail(it.id + " (" + it.kind + "): " + m);
        }

        if (oracle) {
            auto o = runReference(python, script, native, it.notes);
            if (!o.ran || o.exit != 0) {
                if (!native.empty())
                    fail("oracle error: " + native + ": " + it.id + ": exit " + std::to_string(o.exit) + ": " + o.err.substr(0, 300));
                else
                    fail(it.id + ": oracle failure, exit " + std::to_string(o.exit) + ": " + o.err.substr(0, 300));
                continue;
            }
            Multiset ref;
            for (const auto& f : o.json["findings"].asArray())
                if (isVl(f["rule_id"].asString())) ref.insert(keyOfJson(f));
            std::map<std::string, std::string> refNa;
            for (const auto& n : o.json["not_applicable"].asArray())
                if (n["tick"].isNull() && isVl(n["rule_id"].asString())) refNa[n["rule_id"].asString()] = n["reason"].asString();
            bool agree = ref == got;
            if (it.kind == "rule") agree = agree && refNa == ruleNaDict(r);
            if (!agree) {
                if (kLabelDefects.count(it.id)) ++oracleDefects;
                else fail(it.id + ": oracle disagrees: product " + show(got) + " reference " + show(ref));
            } else {
                ++oracleCompared;
            }
        }
    }
    EXPECT(perKind["worked"] >= 20 && perKind["rule"] >= 150 && perKind["cadence"] >= 20, "passage selection too small");

    microCases();
    songAdapterCases();
    refusalsAndScope(dev);

    // Independence scan (a proxy, B5): no product or test source names the reference directory.
    {
        const std::string n1 = std::string("theory") + "_reference", n2 = std::string("theory/") + "reference";
        for (const char* f : {"src/theory/checkers_voice.cpp", "src/analysis/metric_voice_findings.cpp", "include/midigenesis/theory/checkers.h",
                              "tests/r6/theory/voice/voice_checkers_check.cpp", "tests/r6/theory/voice/voice_consistency_check.cpp"}) {
            const std::string t = readText(root / f);
            EXPECT(!t.empty(), std::string("independence scan: cannot read ") + f);
            EXPECT(t.find(n1) == std::string::npos && t.find(n2) == std::string::npos, std::string("independence scan: reference path in ") + f);
        }
    }
    if (!oracle) {
        std::printf("r6_theory_voice_checkers_check: oracle=skipped (no --oracle or --python/--reference, or script missing)\n");
        ++failures;
    }
    if (failures) {
        std::printf("r6_theory_voice_checkers_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_voice_checkers_check: OK passages=%zu findings=%zu label_defects=%zu oracle=ran kind=%s passages=%zu "
                "oracle_label_defects=%zu (worked=%zu rule=%zu cadence=%zu)\n",
                items.size(), nFindings, labelDefects, oracleKind, oracleCompared, oracleDefects, perKind["worked"], perKind["rule"], perKind["cadence"]);
    return 0;
}
