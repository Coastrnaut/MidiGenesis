// MG-877 core.r6_theory_v2_checkers (spec US1-US3; FR-001..FR-012, FR-014, FR-016..FR-018; SC-001..SC-004, SC-006).
// Written from contracts/theory-definitions-v2.md (V5-V8, V11, V13), amendment A1 and the MG-877 spec:
//   1. the twelve acceptance fixtures of the version 2 set: vl.* findings equal the label's `expected` (matching key
//      and severity), no finding of an `expected_absent` vl.* rule; `cd.pac_appoggiatura_nct` is PAC with top 72 through
//      the version 2 cadence entry point;
//   2. oracle: every version 2 development passage checked by the MG-728 reference `check --definitions 2` as a black
//      box (python -I; the script path comes from the command line only), compared by the matching key of TD 15 over
//      every vl.* rule; constructed performed passages compared with `--performed` (findings and off-grid diagnostics);
//      the known-label-defects list (FR-018) is the only allowed mismatch;
//   3. version 1 identity on the version 1 development fixtures (default = explicit version 1, no version 2 field);
//   4. micro-cases: V5 rest at tc - 1, V8 window edge and notes between, V6 exactly one beat, V11 contrary, sep/1 on an
//      overlapping pad (version 1 refusal, version 2 lines), pop severities, option refusals, pre/1 snap/bridge/
//      diagnostics, cadence refusal;
//   5. independence scan (a proxy): the MG-877 product and test sources name no reference path.
// Usage: r6_theory_v2_checkers_check <v2 dev dir> <v1 dev dir> <source root> <cadence test dir> --python <exe>
//        --reference <script>
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../cadence/cadence_support.h"
#include "midigenesis/core/json.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/checkers_cadence_v2.h"
#include "midigenesis/theory/preprocess_v2.h"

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

// FR-018 known-label-defects list: passage id -> deciding definitions sentence. Empty: no disagreement accepted.
// MG-887 (merged after MG-877's spec) added amendment A2 to the version 2 definitions and reference version 3: TD 9
// step 4 tests r of TD 9 step 3, so degree 5 struck in [tc, tc + 480] by an inner voice over I is no finding. MG-877
// implements V8 as its spec states it (before A2); A2 in the product is a new MG id (FR-018). Exactly these two
// passages differ, each by one vl.unresolved_leading_tone the reference no longer reports.
const std::map<std::string, std::string> kLabelDefects = {
    {"hn.seventh_held_chord_tone-chorale-k00maj-0180", "amendment A2 (MG-887): TD 9 step 4 with the step-3 r; product follows V8 before A2"},
    {"hn.seventh_held_chord_tone-chorale-k01min-0183", "amendment A2 (MG-887): TD 9 step 4 with the step-3 r; product follows V8 before A2"},
};

const std::vector<std::string> kAcceptance = {
    "lt.tied_into_i",      "sv.prepared_unresolved", "sv.prepared_resolved", "vc.crossed_whole",
    "vc.crossed_restruck", "pf.crossed_pop",         "hn.lt_retardation",    "hn.seventh_suspended",
    "lt.passing_away",     "cd.pac_appoggiatura_nct", "dp.similar",          "hn.dp_contrary"};

struct OracleResult {
    bool ran = false;
    int exit = 0;
    std::string err;
    Json json;
};

OracleResult runReference(const std::string& python, const std::string& script, const fs::path& notes, const fs::path& errFile,
                          bool performed) {
    OracleResult r;
    const std::string cmd = "\"\"" + python + "\" -I \"" + script + "\" check \"" + notes.string() + "\" --definitions 2" +
                            (performed ? " --performed" : "") + " 2> \"" + errFile.string() + "\"\"";
#ifdef _WIN32
    FILE* pipe = _popen(cmd.c_str(), "r");
#else
    FILE* pipe = popen(cmd.c_str(), "r");
#endif
    if (!pipe) { r.exit = -1; return r; }
    std::string out;
    char buf[4096];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, pipe)) > 0) out.append(buf, n);
#ifdef _WIN32
    r.exit = _pclose(pipe);
#else
    r.exit = pclose(pipe);
#endif
    r.err = readText(errFile);
    r.ran = true;
    if (r.exit == 0) {
        auto j = Json::parse(out);
        if (j.ok()) r.json = j.value();
        else r.exit = -2;
    }
    return r;
}

VoiceCheckOptions v2(CheckInput in = CheckInput::Score, std::string pre = {}) {
    VoiceCheckOptions o;
    o.definitionsVersion = 2;
    o.input = in;
    o.preprocessing = std::move(pre);
    return o;
}

// ---- micro-case builders ----
struct V {
    std::string name;
    std::vector<VoiceNote> notes;
};
VoicedPassage passage(const std::vector<V>& voices, std::vector<ChordSpan> chords = {}, std::string texture = "chorale") {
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
    p.keys.push_back({0, PassageKey{0, false}});
    p.chords = std::move(chords);
    return p;
}
ChordSpan span(Tick t, Tick d, const std::string& roman, int root, std::vector<int> pcs, std::optional<int> seventh = std::nullopt) {
    ChordSpan s;
    s.tick = t;
    s.duration = d;
    s.roman = roman;
    s.rootPc = root;
    s.pcs = std::move(pcs);
    s.seventhPc = seventh;
    return s;
}
// iii (0-960) V (960-1920) I (1920-3840), C major.
std::vector<ChordSpan> iiiVI() {
    return {span(0, 960, "iii", 4, {4, 7, 11}), span(960, 960, "V", 7, {2, 7, 11}), span(1920, 1920, "I", 0, {0, 4, 7})};
}
std::size_t count(const VoiceCheckReport& r, const std::string& rule) {
    return static_cast<std::size_t>(std::count_if(r.findings.begin(), r.findings.end(), [&](const Finding& f) { return f.ruleId == rule; }));
}
VoiceCheckReport run(const VoicedPassage& p, const VoiceCheckOptions& o, const std::string& what) {
    auto r = checkVoiceLeading(p, o);
    if (!r.ok()) {
        fail(what + ": refused " + r.error().code + " " + r.error().message);
        return {};
    }
    return r.value();
}

void microCases() {
    // V5: the voice rests at tc - 1 -> no tendency note.
    {
        auto p = passage({{"S", {{960, 480, 71}, {1920, 960, 67}}}, {"B", {{960, 960, 43}, {1920, 960, 48}}}}, iiiVI());
        EXPECT(count(run(p, v2(), "v5 rest"), "vl.unresolved_leading_tone") == 0, "V5: rest at tc - 1 gives no finding");
        p.voices[0].notes = {{960, 960, 71}, {1920, 960, 67}};
        const auto r = run(p, v2(), "v5 held");
        EXPECT(count(r, "vl.unresolved_leading_tone") == 1, "V5/TD 9: B4 -> G4 outer voice is a finding");
    }
    // V8 item 1: resolution exactly at tc + 480 through one non-chord tone resolves; at tc + 481 it does not.
    {
        auto p = passage({{"S", {{960, 960, 71}, {1920, 480, 74}, {2400, 480, 72}}}, {"B", {{960, 960, 43}, {1920, 960, 48}}}}, iiiVI());
        EXPECT(count(run(p, v2(), "v8 edge"), "vl.unresolved_leading_tone") == 0, "V8: C5 at tc + 480 after one NCT resolves");
        p.voices[0].notes = {{960, 960, 71}, {1920, 520, 74}, {2440, 440, 72}};
        EXPECT(count(run(p, v2(), "v8 late"), "vl.unresolved_leading_tone") == 1, "V8: C5 at tc + 520 does not resolve");
        // A chord tone between (E5 over I) does not count as an ornament.
        p.voices[0].notes = {{960, 960, 71}, {1920, 240, 76}, {2160, 720, 72}};
        EXPECT(count(run(p, v2(), "v8 chord tone"), "vl.unresolved_leading_tone") == 1, "V8: a chord tone between gives a finding");
        // Two notes between -> finding.
        p.voices[0].notes = {{960, 960, 71}, {1920, 120, 74}, {2040, 120, 69}, {2160, 720, 72}};
        EXPECT(count(run(p, v2(), "v8 two between"), "vl.unresolved_leading_tone") == 1, "V8: two notes between give a finding");
        // Version 1 on the first shape (D5 then C5): a finding by TD 9 step 3 (r = D5).
        p.voices[0].notes = {{960, 960, 71}, {1920, 480, 74}, {2400, 480, 72}};
        EXPECT(count(run(p, {}, "v1 nct"), "vl.unresolved_leading_tone") == 1, "V1: TD 9 step 3 unchanged");
    }
    // V6: one inverted onset lasting exactly one beat is a finding; 440 ticks is not.
    {
        auto p = passage({{"U", {{0, 480, 72}, {480, 480, 64}, {960, 480, 72}}}, {"L", {{0, 1440, 67}}}});
        auto r = run(p, v2(), "v6 beat");
        EXPECT(count(r, "vl.voice_crossing") == 1, "V6: one inverted onset lasting 480 ticks is a finding");
        if (!r.findings.empty()) EXPECT(r.findings[0].evidence["persistence_ticks"].asInt() == 480, "V6: persistence_ticks 480");
        p.voices[0].notes = {{0, 480, 72}, {480, 440, 64}, {920, 520, 72}};
        EXPECT(count(run(p, v2(), "v6 short"), "vl.voice_crossing") == 0, "V6: 440 ticks is not a finding");
        p.voices[0].notes = {{0, 480, 72}, {480, 480, 64}, {960, 480, 72}};
        EXPECT(count(run(p, {}, "v1 one onset"), "vl.voice_crossing") == 0, "V1: one inverted onset stays a negative (D1)");
    }
    // V11: similar into a fifth from a tritone is a finding; contrary is not; version 1 refuses the rule id.
    {
        auto p = passage({{"U", {{0, 480, 77}, {480, 480, 79}}}, {"L", {{0, 480, 71}, {480, 480, 72}}}});
        auto r = run(p, v2(), "v11");
        EXPECT(count(r, "vl.dim_to_perfect_fifth") == 1, "V11: F5/B4 -> G5/C5 is a finding");
        p.voices[1].notes = {{0, 480, 71}, {480, 480, 60}};
        EXPECT(count(run(p, v2(), "v11 contrary"), "vl.dim_to_perfect_fifth") == 0, "V11: contrary motion is not a finding");
        VoiceCheckOptions o;
        o.rules = {"vl.dim_to_perfect_fifth"};
        EXPECT(!checkVoiceLeading(p, o).ok(), "V11: version 1 refuses vl.dim_to_perfect_fifth");
    }
    // V7 sep/1: an overlapping pad voice; version 1 refuses, version 2 splits into lines.
    {
        auto p = passage({{"M", {{0, 960, 76}, {960, 960, 77}}},
                          {"C1", {{0, 960, 67}, {0, 960, 64}, {960, 960, 69}, {960, 960, 65}}},
                          {"Bs", {{0, 960, 48}, {960, 960, 41}}}},
                         {}, "pop");
        auto v1 = checkVoiceLeading(p, {});
        EXPECT(!v1.ok() && v1.error().code == "theory.voice_not_monophonic", "sep/1: version 1 refuses the overlapping pad");
        auto r = run(p, v2(), "sep1");
        std::set<std::string> names;
        for (const auto& f : r.findings) for (const auto& v : f.voices) names.insert(v);
        EXPECT(!names.count("C1"), "sep/1: no finding names the unseparated pad");
        for (const auto& f : r.findings) {
            const bool line = std::any_of(f.voices.begin(), f.voices.end(), [](const std::string& v) { return v.rfind("C1.", 0) == 0; });
            EXPECT(line == f.evidence.contains("separation"), "sep/1: separation mark exactly on separated lines (" + f.ruleId + ")");
        }
        PassageVoice pad = p.voices[1];
        const auto lines = separateSep1(pad);
        EXPECT(lines.size() == 2 && lines[0].name == "C1.1" && lines[1].name == "C1.2" && lines[0].notes[0].pitch == 67 &&
                   lines[1].notes[1].pitch == 65,
               "sep/1: lines ranked by pitch, highest first");
        EXPECT(separateSep1(p.voices[0]).size() == 1 && separateSep1(p.voices[0])[0].name == "M", "sep/1: a monophonic voice is unchanged");
    }
    // V7 pop scope: M-C1 crossing at info, C1-C2 crossing at warning.
    {
        auto p = passage({{"M", {{0, 1920, 60}}}, {"C1", {{0, 1920, 64}}}, {"C2", {{0, 1920, 67}}}, {"Bs", {{0, 1920, 36}}}}, {}, "pop");
        auto r = run(p, v2(), "pop");
        bool mc1 = false, c1c2 = false;
        for (const auto& f : r.findings) {
            if (f.ruleId != "vl.voice_crossing") continue;
            if (f.voices == std::vector<std::string>{"M", "C1"}) mc1 = f.severity == "info" && f.evidence["kind"].asString() == "observation";
            if (f.voices == std::vector<std::string>{"C1", "C2"}) c1c2 = f.severity == "warning" && f.evidence["kind"].asString() == "verdict";
        }
        EXPECT(mc1, "V7: M-C1 crossing is info / observation");
        EXPECT(c1c2, "V7: C1-C2 crossing is warning / verdict");
    }
    // Options.
    {
        auto p = passage({{"U", {{0, 480, 72}}}, {"L", {{0, 480, 60}}}});
        VoiceCheckOptions bad;
        bad.definitionsVersion = 3;
        auto r = checkVoiceLeading(p, bad);
        EXPECT(!r.ok() && r.error().code == "theory.notes_invalid", "options: version 3 refused");
        VoiceCheckOptions perf1;
        perf1.input = CheckInput::Performed;
        perf1.preprocessing = "pre/1";
        r = checkVoiceLeading(p, perf1);
        EXPECT(!r.ok() && r.error().code == "theory.notes_invalid", "options: performed under version 1 refused");
        r = checkVoiceLeading(p, v2(CheckInput::Performed));
        EXPECT(!r.ok() && r.error().code == "theory.preprocessing_missing" && r.error().message.find("micro") != std::string::npos,
               "V13: performed input without pre/1 refused, naming the passage");
        r = checkVoiceLeading(p, v2(CheckInput::Score, "pre/2"));
        EXPECT(!r.ok() && r.error().code == "theory.notes_invalid", "options: unknown preprocessing step refused");
    }
    // pre/1: snap within 30 ticks (tie to the PPQ/4 point), bridge a short rest, off-grid onsets reported.
    {
        const auto r = applyPre1({{10, 450, 60}, {500, 400, 62}, {1000, 900, 64}, {1940, 440, 65}}, 480);
        EXPECT(r.notes[0].onset == 0 && r.notes[0].end() == 480, "pre/1: 10 -> 0, end 460 -> 480");
        EXPECT(r.notes[1].onset == 480 && r.notes[1].end() == 880, "pre/1: 500 -> 480, end 900 -> 880 (the 120-tick rest stays)");
        EXPECT(r.notes[2].onset == 1000 && r.offGridOnsets == std::vector<Tick>{1000}, "pre/1: 1000 (40 from 960 and 1040) stays off the grid");
        EXPECT(r.notes[3].onset == 1920, "pre/1: 1940 -> 1920");
        const auto t = applyPre1({{0, 460, 60}, {560, 400, 62}}, 480);
        EXPECT(t.notes[0].end() == 560, "pre/1: an 80-tick rest (< PPQ/4) is bridged");
        auto p = passage({{"U", {{0, 480, 72}, {500, 460, 74}}}, {"L", {{0, 480, 60}, {500, 460, 62}}}});
        auto rep = run(p, v2(CheckInput::Performed, "pre/1"), "pre1 parallel");
        EXPECT(rep.preprocessing == "pre/1" && count(rep, "vl.parallel_octaves_unisons") == 1, "pre/1: snapped parallel octaves found");
        const Json j = reportToJson(rep);
        EXPECT(j["preprocessing"].asString() == "pre/1" && j["definitions_version"].asInt() == 2, "pre/1: report records pre/1 and version 2");
        p.voices[0].notes = {{0, 480, 72}, {520, 440, 74}};
        p.voices[1].notes = {{0, 480, 60}, {520, 440, 62}};
        rep = run(p, v2(CheckInput::Performed, "pre/1"), "pre1 diag");
        EXPECT(count(rep, "vl.parallel_octaves_unisons") == 0 && rep.diagnostics.size() == 1 && rep.offGrid.size() == 4,  // 0 (bridged end 520) and 520, per voice
               "pre/1: a finding at a note still off the grid is a diagnostic");
    }
    // Cadence entry point: refusal and pre/1 record.
    {
        std::vector<cadtest::VoiceIn> voices = {{"S", {{0, 960, 74}, {960, 970, 72}}}, {"B", {{0, 960, 43}, {960, 960, 48}}}};
        std::vector<cadtest::ChordIn> chords = {{0, 960, "V", 7, {7, 11, 2}}, {960, 960, "I", 0, {0, 4, 7}}};
        Composition c = cadtest::buildComposition(voices, chords, 0, false);
        c.title = "micro_song";
        CadenceV2Options o;
        o.input = CheckInput::Performed;
        auto r = checkCadencesDefinitionsV2(c, o);
        EXPECT(!r.ok() && r.error().code == "theory.preprocessing_missing" && r.error().message.find("micro_song") != std::string::npos,
               "V13 cadence: performed without pre/1 refused, naming the song");
        o.preprocessing = "pre/1";
        o.base.phraseEnds = std::vector<Tick>{960};
        r = checkCadencesDefinitionsV2(c, o);
        EXPECT(r.ok() && r.value().preprocessing == "pre/1", "V13 cadence: pre/1 applied");
        if (r.ok()) {
            const Json j = toJson(r.value());
            EXPECT(j["preprocessing"].asString() == "pre/1" && j["definitions_version"].asInt() == 2, "V13 cadence: JSON records pre/1");
        }
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_v2_checkers_check, int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr, "usage: r6_theory_v2_checkers_check <v2 dev> <v1 dev> <source root> <cadence dir> [--python <exe> --reference <script>]\n");
        return 2;
    }
    const fs::path dev2 = argv[1], dev1 = argv[2], root = argv[3];
    std::string python, script;
    for (int i = 5; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--python") python = argv[i + 1];
        if (std::string(argv[i]) == "--reference") script = argv[i + 1];
    }
    const bool oracle = !python.empty() && !script.empty() && fs::exists(script);
    const fs::path tmp = fs::temp_directory_path() / ("mg877_" + std::to_string(reinterpret_cast<std::uintptr_t>(&python)) + "_" +
                                                     std::to_string(static_cast<long long>(std::time(nullptr))));
    const mgtest::TempGuard tempGuard(tmp);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(tmp);
    const fs::path errFile = tmp / "stderr.txt";

    // 1 + 2: every version 2 development passage.
    std::size_t passages = 0, compared = 0, mismatches = 0, acceptanceOk = 0, defects = 0;
    std::vector<fs::path> labels;
    for (const auto& e : fs::directory_iterator(dev2 / "dev")) {
        const std::string n = e.path().filename().string();
        if (n.size() > 11 && n.compare(n.size() - 11, 11, ".label.json") == 0) labels.push_back(e.path());
    }
    std::sort(labels.begin(), labels.end());
    for (const auto& lp : labels) {
        auto lab = Json::parse(readText(lp));
        if (!lab.ok()) { fail("label does not parse: " + lp.string()); continue; }
        const Json& l = lab.value();
        const std::string id = l["passage_id"].asString();
        const fs::path notes = dev2 / "dev" / l["files"]["notes"].asString();
        auto nl = Json::parse(readText(notes));
        if (!nl.ok()) { fail(id + ": notes do not parse"); continue; }
        auto vp = voicedPassageFromNotes(nl.value(), l["texture"].asString(), 2);
        if (!vp.ok()) { fail(id + ": refused " + vp.error().message); continue; }
        auto rep = checkVoiceLeading(vp.value(), v2());
        if (!rep.ok()) { fail(id + ": check refused " + rep.error().message); continue; }
        ++passages;
        const auto& r = rep.value();
        const Json rj = reportToJson(r);
        EXPECT(rj["definitions_sha256"].asString() == kTheoryDefinitionsV2Sha256 && rj["definitions_version"].asInt() == 2, id + ": v2 report header");
        for (const auto& f : r.findings) EXPECT(findingToJson(f)["definitions_sha256"].asString() == kTheoryDefinitionsV2Sha256, id + ": finding hash");
        auto again = checkVoiceLeading(vp.value(), v2());
        EXPECT(again.ok() && reportToJson(again.value()).dump() == rj.dump(), id + ": not deterministic");
        Multiset got;
        std::map<std::string, std::string> sev;
        for (const auto& f : r.findings) {
            got.insert(keyOf(f));
            sev[keyOf(f)] = f.severity;
        }
        if (std::find(kAcceptance.begin(), kAcceptance.end(), id) != kAcceptance.end()) {
            Multiset want;
            bool ok = true;
            for (const auto& f : l["expected"].asArray()) {
                if (!isVl(f["rule_id"].asString())) continue;
                want.insert(keyOfJson(f));
                if (sev.count(keyOfJson(f)) && sev[keyOfJson(f)] != f["severity"].asString()) {
                    ok = false;
                    fail(id + ": severity of " + keyOfJson(f));
                }
            }
            std::set<std::string> wantRules;
            for (const auto& w : want) wantRules.insert(ruleOfKey(w));
            Multiset scored;
            for (const auto& g : got)
                if (wantRules.count(ruleOfKey(g))) scored.insert(g);
            if (scored != want) {
                ok = false;
                fail(id + ": acceptance " + show(scored) + " expected " + show(want));
            }
            for (const auto& a : l["expected_absent"].asArray()) {
                const std::string rule = a.asString();
                if (!isVl(rule)) continue;
                for (const auto& g : got)
                    if (ruleOfKey(g) == rule) {
                        ok = false;
                        fail(id + ": " + rule + " expected absent, got " + g);
                    }
            }
            if (id == "cd.pac_appoggiatura_nct") {
                std::string err;
                auto cp = cadtest::loadPassage(notes, err);
                if (!cp) { ok = false; fail(id + ": cadence load " + err); }
                else {
                    CadenceV2Options o;
                    o.base.phraseEnds = cp->phraseEnds;
                    o.base.voiceOrder = cp->voiceOrder;
                    auto cr = checkCadencesDefinitionsV2(cp->comp, o);
                    const bool pac = cr.ok() && cr.value().result.chordMap.findings.size() == 1 &&
                                     cr.value().result.chordMap.findings[0].subtype == "PAC" &&
                                     cr.value().result.chordMap.findings[0].evidence["top"].asInt() == 72;
                    if (!pac) { ok = false; fail(id + ": chord-map cadence is not PAC with top 72"); }
                }
            }
            if (ok) ++acceptanceOk;
        }
        if (oracle) {
            auto o = runReference(python, script, notes, errFile, false);
            if (!o.ran || o.exit != 0) {
                fail(id + ": oracle failure, exit " + std::to_string(o.exit) + ": " + o.err.substr(0, 300));
                continue;
            }
            Multiset ref;
            for (const auto& f : o.json["findings"].asArray())
                if (isVl(f["rule_id"].asString())) ref.insert(keyOfJson(f));
            if (ref != got) {
                if (kLabelDefects.count(id)) ++defects;
                else {
                    ++mismatches;
                    fail(id + ": oracle disagrees: product " + show(got) + " reference " + show(ref));
                }
            } else {
                ++compared;
            }
        }
    }
    EXPECT(passages >= 150, "too few version 2 passages");

    // 2b: performed passages against the reference with --performed.
    if (oracle) {
        struct Perf { std::string id; std::vector<std::vector<std::vector<int>>> voices; };
        const std::vector<Perf> perf = {
            {"perf.octaves_snapped", {{{0, 470, 72}, {505, 450, 74}, {965, 940, 76}}, {{12, 470, 60}, {490, 470, 62}, {950, 960, 64}}}},
            {"perf.off_grid", {{{0, 480, 72}, {520, 440, 74}}, {{0, 480, 60}, {520, 440, 62}}}},
            {"perf.short_rest", {{{0, 400, 72}, {480, 480, 79}}, {{0, 480, 60}, {480, 480, 72}}, {{0, 470, 48}, {470, 490, 41}}}}};
        for (const auto& pc : perf) {
            JsonArray voices;
            int rank = 0;
            for (const auto& v : pc.voices) {
                JsonArray ns;
                for (const auto& n : v)
                    ns.push_back(Json(JsonObject{{"tick", Json(n[0])}, {"dur", Json(n[1])}, {"pitch", Json(n[2])}}));
                voices.push_back(Json(JsonObject{{"name", Json("V" + std::to_string(rank))}, {"notes", Json(std::move(ns))},
                                                 {"profile", Json("example.open")}, {"range", Json(JsonArray{Json(0), Json(127)})},
                                                 {"rank", Json(rank)}}));
                ++rank;
            }
            const Json nl(JsonObject{{"schema", Json("mg.theory.notes/1")}, {"passage_id", Json(pc.id)}, {"ppq", Json(480)},
                                     {"meter", Json(JsonArray{Json(4), Json(4)})}, {"bars", Json(2)}, {"chords", Json(JsonArray{})},
                                     {"key", Json(JsonObject{{"mode", Json("major")}, {"tonic_pc", Json(0)}})},
                                     {"phrase_ends", Json(JsonArray{})}, {"voices", Json(std::move(voices))}});
            const fs::path file = tmp / (pc.id + ".notes.json");
            { std::ofstream out(file, std::ios::binary); out << nl.dump(); }
            auto vp = voicedPassageFromNotes(nl, "chorale", 2);
            if (!vp.ok()) { fail(pc.id + ": refused " + vp.error().message); continue; }
            auto rep = checkVoiceLeading(vp.value(), v2(CheckInput::Performed, "pre/1"));
            if (!rep.ok()) { fail(pc.id + ": check refused " + rep.error().message); continue; }
            auto o = runReference(python, script, file, errFile, true);
            if (!o.ran || o.exit != 0) { fail(pc.id + ": oracle failure " + o.err.substr(0, 300)); continue; }
            Multiset got, ref, gotDiag, refDiag;
            for (const auto& f : rep.value().findings) got.insert(keyOf(f));
            for (const auto& f : rep.value().diagnostics) gotDiag.insert(keyOf(f));
            for (const auto& g : rep.value().offGrid) gotDiag.insert("off_grid|" + g.voice + "|" + std::to_string(g.tick));
            for (const auto& f : o.json["findings"].asArray()) if (isVl(f["rule_id"].asString())) ref.insert(keyOfJson(f));
            for (const auto& d : o.json["diagnostics"].asArray()) {
                if (d.contains("rule_id")) refDiag.insert(keyOfJson(d));
                else refDiag.insert("off_grid|" + d["voices"].asArray()[0].asString() + "|" + std::to_string(d["tick"].asInt()));
            }
            EXPECT(o.json["preprocessing"].asString() == "pre/1", pc.id + ": reference did not apply pre/1");
            if (got != ref || gotDiag != refDiag) {
                ++mismatches;
                fail(pc.id + ": performed oracle disagrees: product " + show(got) + show(gotDiag) + " reference " + show(ref) + show(refDiag));
            } else {
                ++compared;
            }
        }
    }

    // 3: version 1 identity on the version 1 development fixtures.
    std::size_t v1Checked = 0;
    for (const auto& e : fs::directory_iterator(dev1)) {
        const std::string n = e.path().filename().string();
        if (n.size() < 11 || n.compare(n.size() - 11, 11, ".notes.json") != 0) continue;
        auto nl = Json::parse(readText(e.path()));
        if (!nl.ok()) continue;
        auto vp = voicedPassageFromNotes(nl.value());
        if (!vp.ok()) continue;
        VoiceCheckOptions explicit1;
        explicit1.definitionsVersion = 1;
        auto a = checkVoiceLeading(vp.value());
        auto b = checkVoiceLeading(vp.value(), explicit1);
        if (!a.ok() || !b.ok()) continue;
        const Json ja = reportToJson(a.value());
        EXPECT(ja.dump() == reportToJson(b.value()).dump(), n + ": default and explicit version 1 differ");
        EXPECT(!ja.contains("definitions_version") && !ja.contains("preprocessing") && !ja.contains("diagnostics") &&
                   ja["definitions_sha256"].asString() == kTheoryDefinitionsSha256,
               n + ": version 1 report carries a version 2 field");
        for (const auto& f : a.value().findings)
            EXPECT(!f.evidence.contains("persistence_ticks") && !f.evidence.contains("separation") && f.ruleId != "vl.dim_to_perfect_fifth",
                   n + ": version 1 finding carries version 2 content");
        ++v1Checked;
    }
    EXPECT(v1Checked >= 300, "too few version 1 passages for the identity check");

    microCases();

    // 5: independence scan (a proxy).
    {
        const std::string n1 = std::string("theory") + "_reference", n2 = std::string("theory/") + "reference";
        for (const char* f : {"src/theory/checkers_voice.cpp", "src/theory/preprocess_v2.cpp", "src/theory/checkers_cadence_v2.cpp",
                              "include/midigenesis/theory/checkers.h", "include/midigenesis/theory/preprocess_v2.h",
                              "include/midigenesis/theory/checkers_cadence_v2.h", "tests/r6/theory/v2/v2_checkers_check.cpp"}) {
            const std::string t = readText(root / f);
            EXPECT(!t.empty(), std::string("independence scan: cannot read ") + f);
            EXPECT(t.find(n1) == std::string::npos && t.find(n2) == std::string::npos, std::string("independence scan: reference path in ") + f);
        }
    }
    std::error_code ec;
    fs::remove_all(tmp, ec);
    if (!oracle) {
        std::printf("r6_theory_v2_checkers_check: oracle=skipped (no --python/--reference or script missing)\n");
        ++failures;
    }
    if (failures) {
        std::printf("r6_theory_v2_checkers_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_v2_checkers_check: OK passages=%zu acceptance=%zu/%zu oracle=ran compared=%zu mismatches=%zu "
                "label_defects=%zu v1_identity=%zu\n",
                passages, acceptanceOk, kAcceptance.size(), compared, mismatches, defects, v1Checked);
    return 0;
}
