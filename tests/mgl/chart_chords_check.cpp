// MG-3599 (design v2 F4): declared chords in MG Chart dialect version 2. Cases:
//   reader - version-2 copies of the two fixtures (CHART 2, CHORDS lines on every other section) read the chords, keep
//            every note and give the recorded MIDI hash (SC-002); five planted errors per dialect at their lines with
//            their codes and no other new finding (SC-004); a CHORDS line without CHART 2 reads as before.
//   fit    - a planted chart with 10 strong-beat bass notes, 7 on chord tones: one chord-fit note, 3 located misses,
//            still accepted (SC-003); the version-2 JSON fields, absent for version 1; MCP chart.check equal.
//   tools  - F6 analysis reads the declared chords, F5 leaves CHORDS lines alone, F8 refuses a changed chord, F3 allows
//            a chord change only inside its time range, F2 has nothing to send (no error) (SC-006).
// Argument 2 is the fixture folder (tests/fixtures/chart). Reads only; no provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_format.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/chart_refresh.h"
#include "../../src/orchestration/chart_patch_internal.h"

#define CK(x) do { if (!(x)) { std::printf("chart_chords_check: FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (false)

namespace {
using namespace mg;
using namespace mg::chart;
namespace cp = mg::ws::chartproj;

std::string slurp(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>{f}, {});
}
std::vector<std::string> linesOf(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string ln;
    while (std::getline(in, ln)) out.push_back(ln);
    return out;
}
std::string joinLines(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += x + "\n";
    return s;
}
std::map<std::string, std::string> expectedHashes(const std::string& dir) {
    std::map<std::string, std::string> out;
    for (const auto& ln : linesOf(slurp(dir + "/expected.tsv"))) {
        if (ln.empty() || ln[0] == '#') continue;
        const auto a = ln.find('\t'), b = ln.rfind('\t');
        std::string h = ln.substr(b + 1);
        if (!h.empty() && h.back() == '\r') h.pop_back();
        out[ln.substr(0, a)] = h;
    }
    return out;
}

// A version-2 copy: CHART 2 first, and CHORDS 1-<bars> Em after every other SECTION line.
std::string versionTwo(const std::string& text, int* withChords) {
    std::vector<std::string> out = {"CHART 2"};
    int sections = 0;
    *withChords = 0;
    for (auto ln : linesOf(text)) {
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        out.push_back(ln);
        if (ln.rfind("SECTION ", 0) != 0) continue;
        const auto at = ln.find("bars=");
        if (at == std::string::npos || sections++ % 2) continue;
        const int bars = std::atoi(ln.c_str() + at + 5);
        out.push_back("CHORDS 1-" + std::to_string(bars) + " Em");
        ++*withChords;
    }
    return joinLines(out);
}

std::string notesOf(const Composition& c) {
    std::string s;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            s += std::to_string(n.id) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + " " + std::to_string(n.pitch) + " " +
                 std::to_string(n.velocity) + " " + n.motifId + "\n";
    return s;
}

int newFindings(const ChartCheck& base, const ChartCheck& planted, std::vector<Diagnostic>* added) {
    std::map<std::string, int> seen;
    for (const auto& f : base.findings) ++seen[f.code + "|" + f.message];
    for (const auto& f : planted.findings)
        if (f.code != "chart.check.chord_fit" && seen[f.code + "|" + f.message]-- <= 0) added->push_back(f);  // a valid planted chord may add a fit note
    return static_cast<int>(added->size());
}

const char* kInd =
    "CHART 2\nSONG \"Chords Ind\"\nTEMPO 120\nMETRE 4/4\nPAT riff GTL\nG X.X. X.X. X.X. X.X. : E2\nPAT bassA BASS\nG X... X... X... X... : E1\n"
    "SECTION \"Verse\" bars=4\n1-4 riff, bassA\nEND OF SONG\n";
const char* kFunk =
    "CHART 2\nSONG \"Chords Funk\"\nTEMPO 100\nMETRE 4/4\nSWING 56\nPAT bassV BASS len=0.9\nG x... x.x. x... x.x. : A1\n"
    "SECTION \"Verse\" bars=4\n1-4 bassV\nEND OF SONG\n";

int caseReader(const std::string& dir) {
    const auto want = expectedHashes(dir);
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string name = d == Dialect::Industrial ? "industrial-035.mgchart" : "funk-002.mgchart";
        const std::string v1 = slurp(dir + "/" + name);
        CK(!v1.empty());
        int withChords = 0;
        const std::string v2 = versionTwo(v1, &withChords);
        CK(withChords > 0);
        ChartDocument doc1 = readChart(v1, d), doc2 = readChart(v2, d);
        CK(doc1.version == 1 && doc2.version == 2);
        int read = 0;
        for (const auto& s : doc2.sections) read += s.chords.empty() ? 0 : 1;
        CK(read == withChords);
        ExpandOptions writtenBy;  // the delivered songs' writer, as core.chart_expand gives it (MG-172)
        writtenBy.model = "claude-opus-5-5";
        writtenBy.legacyKeylessSmf = true;
        const auto c1 = compileChart(v1, d, writtenBy), c2 = compileChart(v2, d, writtenBy);
        CK(c1.ok() && c2.ok());
        CK(sha256Hex(c2.value().smf) == want.at(name) && c2.value().smf == c1.value().smf);  // SC-002
        const Composition s1 = toComposition(c1.value().song, c1.value().doc), s2 = toComposition(c2.value().song, c2.value().doc);
        CK(notesOf(s1) == notesOf(s2));  // FR-004: every note, id and occurrence id kept
        CK(s1.chords.empty() && static_cast<int>(s2.chords.size()) == withChords && s2.chords.front().symbol == "Em");
        CK(s2.chords.front().start == s2.timeMap.barToTick(s2.sections.front().startBar));
        CK(s1.metadata.count(cp::kVersionKey) == 0 && s2.metadata.at(cp::kVersionKey) == "2");
        const ChartCheck k1 = checkChart(v1, d), k2 = checkChart(v2, d);
        CK(k1.errors == k2.errors && k1.accepted == k2.accepted);
    }
    // SC-004: five planted errors per dialect, each at its line with its code and nothing else new
    struct Plant {
        std::string line, code;
        bool atTop;  // replaces the CHART line instead of following the SECTION line
    };
    const std::vector<Plant> plants = {{"CHART 9", "chart.version.unknown", true},
                                       {"CHORDS 1-4 Hm", "chart.chords.symbol", false},
                                       {"CHORDS 1-9 Em", "chart.chords.bars", false},
                                       {"CHORDS 1:3 Em", "chart.chords.bars", false},
                                       {"CHORDS 1-2 Em\nCHORDS 2-3 C", "chart.chords.overlap", false}};
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string base = d == Dialect::Industrial ? kInd : kFunk;
        const ChartCheck b = checkChart(base, d);
        CK(b.accepted && b.version == 2);
        for (const auto& p : plants) {
            auto lines = linesOf(base);
            int at = 0;
            if (p.atTop) {
                lines[0] = p.line;
                at = 1;
            } else {
                for (std::size_t i = 0; i < lines.size(); ++i)
                    if (lines[i].rfind("SECTION ", 0) == 0) {
                        lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(i) + 1, p.line);
                        at = static_cast<int>(i) + 2 + (p.code == "chart.chords.overlap" ? 1 : 0);
                        break;
                    }
            }
            const ChartCheck k = checkChart(joinLines(lines), d);
            std::vector<Diagnostic> added;
            // a planted CHART line makes the chart version 1, so the chord summary is gone; only the finding counts
            if (newFindings(b, k, &added) != 1 || added[0].code != p.code || added[0].span.line != at)
                std::printf("chart_chords_check: plant '%s' gave %d new findings, first %s@%d\n", p.line.c_str(), static_cast<int>(added.size()),
                            added.empty() ? "" : added[0].code.c_str(), added.empty() ? 0 : added[0].span.line);
            CK(added.size() == 1 && added[0].code == p.code && added[0].span.line == at && added[0].severity == Severity::Error && !k.accepted);
        }
    }
    // FR-002: without CHART 2 a CHORDS line is read exactly as before (the place error of a section line)
    {
        std::string v1 = kInd;
        v1 = v1.substr(v1.find('\n') + 1);
        const auto at = v1.find("1-4 riff");
        v1.insert(at, "CHORDS 1-4 Em\n");
        const ChartCheck k = checkChart(v1, Dialect::Industrial);
        CK(k.version == 1 && !k.accepted);
        for (const auto& f : k.findings) CK(f.code.rfind("chart.chords.", 0) != 0 && f.code.rfind("chart.version.", 0) != 0);
        CK(checkJson(k)["rules"].asString() == kCheckRules && !checkJson(k).contains("dialect_version"));
    }
    std::puts("chart_chords_check reader: OK");
    return 0;
}

// SC-003: BASS plays E1 on beat 1 and F1 on beat 3 of every bar; E for bars 1-3, E/F for bars 4-5.
const char* kFit =
    "CHART 2\nSONG \"Chord Fit\"\nTEMPO 120\nMETRE 4/4\nPAT bassA BASS\nM E1 8 F1 8\nSECTION \"A\" bars=5\nCHORDS 1-3 E\nCHORDS 4-5 E/F\n"
    "1-5 bassA\nEND OF SONG\n";

int caseFit() {
    const ChartCheck k = checkChart(kFit, Dialect::Industrial);
    int fits = 0;
    for (const auto& f : k.findings) {
        if (f.code != "chart.check.chord_fit") continue;
        ++fits;
        std::printf("chart_chords_check: %s\n", f.message.c_str());
        CK(f.severity == Severity::Note && f.phase == Phase::Check && f.span.line == 7);
        CK(f.message.find("lane BASS: 10 strong-beat notes, 7 on chord tones") != std::string::npos);
        CK(f.message.find("bar 1 beat 3 F1 under E, bar 2 beat 3 F1 under E, bar 3 beat 3 F1 under E") != std::string::npos);
        CK(f.message.find("bar 4") == std::string::npos);
    }
    CK(fits == 1 && k.accepted && k.errors == 0 && firstErrorText(k).empty());  // F2: nothing to send for repair
    const Json j = checkJson(k);
    CK(j["rules"].asString() == kCheckRulesV2 && j["dialect_version"].asInt() == 2);
    CK(j["summary"]["sections_with_chords"].asInt() == 1 && j["summary"]["chord_fit_observed"].asInt() == 1);
    // the same chart as version 1 (no CHART or CHORDS lines): no note, no version-2 field
    std::string v1 = kFit;
    v1 = v1.substr(v1.find('\n') + 1);
    for (const char* cut : {"CHORDS 1-3 E\n", "CHORDS 4-5 E/F\n"}) v1.erase(v1.find(cut), std::string(cut).size());
    const Json j1 = checkJson(checkChart(v1, Dialect::Industrial));
    CK(j1["rules"].asString() == kCheckRules && !j1.contains("dialect_version") && !j1["summary"].contains("chord_fit_observed"));
    CK(j1["counts"]["note"].asInt() + 1 == j["counts"]["note"].asInt());
    // MCP chart.check gives the same object (its output schema takes the version-2 fields)
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    Json a = Json::object();
    a["source"] = Json(std::string(kFit));
    a["dialect"] = Json("industrial");
    const auto viaMcp = registry.call("chart.check", a, ctx);
    CK(viaMcp && !viaMcp->isError && viaMcp->structured.dump() == j.dump());
    std::puts("chart_chords_check fit: OK");
    return 0;
}

int caseTools() {
    const Json options = JsonObject{{"weights", "rock"}};
    // F6: the declared chords feed the chord metrics; version 1 keeps them unknown and has no chords field
    auto a2 = analyzeChart(kFit, Dialect::Industrial, options);
    CK(a2.ok() && a2.value()["chords"]["source"].asString() == "declared" && a2.value()["chords"]["count"].asInt() == 2);
    CK(a2.value()["metrics"]["harmony.chord_tone_ratio"].isNumber());
    std::string v1 = kFit;
    v1 = v1.substr(v1.find('\n') + 1);
    auto a1 = analyzeChart(v1, Dialect::Industrial, options);  // CHORDS lines without CHART 2 are read errors, notes stay
    CK(a1.ok() && !a1.value().contains("chords") && a1.value()["metrics"]["harmony.chord_tone_ratio"].asString() == "unknown");
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    Json args = JsonObject{{"source", std::string(kFit)}, {"dialect", "industrial"}, {"weights", "rock"}};
    const auto viaMcp = registry.call("chart.analyze", args, ctx);
    CK(viaMcp && !viaMcp->isError && viaMcp->structured.dump() == a2.value().dump());
    // F5: no rule touches a CHORDS line (its double space stays), and the proof compares the chord list
    std::string spaced = kFit;
    spaced.replace(spaced.find("CHORDS 1-3 E"), 12, "CHORDS 1-3  E");
    auto f = previewFormat(spaced, Dialect::Industrial);
    CK(f.ok() && f.value().verdict == "identical");
    for (const auto& c : f.value().changes) CK(c.line != 8);
    CK(f.value().formatted.find("CHORDS 1-3  E") != std::string::npos);
    // F8: unchanged chords refresh unchanged; a changed chord is refused with chart.refresh.chords
    auto env = cp::chartEnvelope(kFit, Dialect::Industrial, "test-writer");
    CK(env.ok());
    const Composition base = env.value().score;
    auto same = cp::refreshFromScore(base, "rev");
    CK(same.ok() && same.value().verdict == "unchanged");
    Composition edited = base;
    edited.chords[0].symbol = "F";
    auto refused = cp::refreshFromScore(edited, "rev");
    CK(refused.ok() && refused.value().verdict == "refused" && refused.value().refusals.front().code == "chart.refresh.chords");
    CK(refused.value().mismatch.find("E at tick 0") != std::string::npos);
    // F3: a chord change inside the scope's time range is counted; outside it is out of scope
    namespace pd = mg::orch::chartpatch::detail;
    pd::Scope all;
    all.begin = 0;
    all.end = std::numeric_limits<Tick>::max();
    pd::Counts counts;
    CK(pd::compareScores(base, edited, all, {}, &counts).ok() && counts.chords == 1);
    pd::Scope later;
    later.begin = base.timeMap.barToTick(3);
    later.end = base.timeMap.barToTick(5);
    const auto st = pd::compareScores(base, edited, later, {}, nullptr);
    CK(!st.ok() && st.error().code == "chart.patch.out_of_scope");
    Composition editedLate = base;
    editedLate.chords[1].symbol = "F";
    CK(pd::compareScores(base, editedLate, later, {}, nullptr).ok());
    CK(!pd::sameMusic(base, edited));
    std::puts("chart_chords_check tools: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_chords_check, int argc, char** argv) {
    if (argc < 3) {
        std::puts("chart_chords_check: FAIL usage: chart_chords_check reader|fit|tools <fixture-dir>");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "reader") return caseReader(argv[2]);
    if (c == "fit") return caseFit();
    if (c == "tools") return caseTools();
    std::printf("chart_chords_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
