// MG-3316 (DRAFT-03b, amends MG-1054): key, tempo and metre findings staged as parse or realisation.
//   ac01  brief D minor, plan F major, notes F major: one parse-stage finding at the plan header (planted: the same
//         mismatch reported as realisation-stage is rejected)
//   ac02  plan D minor, notes F major: one realisation-stage finding; tempo and metre staged the same way (planted:
//         no finding, or a parse-stage one, is rejected)
//   ac03  no brief key, plan C major (preset default), notes C major: "coincidental default", never honoured; the
//         honoured and both-stages-wrong cases; MG-1054's own findings unchanged
// Qt-free, offline. Prints "staged_findings_check <case>: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/staged_findings.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

// Whole-note triad tones over eight bars: {root, third, fifth} as MG-1054's K1 fixture (C E G reads C major).
Composition triadSong(int root, int third, int fifth, double bpm = 100, int num = 4, int den = 4) {
    Composition c;
    c.timeMap.setTempo(0, bpm);
    c.timeMap.setMeter(0, num, den);
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.role = TrackRole::Chords;
    const Tick bar = c.timeMap.ticksPerBar(0);
    const int tones[3] = {root, third, fifth};
    for (int i = 0; i < 24; ++i) {
        Note n;
        n.id = c.allocateId();
        n.pitch = 60 + tones[i % 3];
        n.start = (i / 3) * bar;
        n.duration = bar;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

FindingRequest keyOnly(int tonic, const char* scale) {
    FindingRequest q;
    q.key = KeySignature{tonic, scale};
    return q;
}

PropertyVerdict of(const std::vector<PropertyVerdict>& vs, const std::string& property) {
    for (const auto& v : vs)
        if (v.property == property) return v;
    return vs.front();
}

int count(const PropertyVerdict& v, FindingStage s) {
    int n = 0;
    for (const auto& f : v.findings) n += f.stage == s ? 1 : 0;
    return n;
}

// Planted reporters the draft rejects.
FindingStage oneStepReporter() { return FindingStage::Realisation; }      // MG-1054 alone: brief against notes
bool honouredWhenNotesMatch(bool notesMatchPlan) { return notesMatchPlan; }  // any match called honoured

int parseStage() {
    const Composition f = triadSong(5, 9, 0);  // F A C
    const auto vs = stagedFindings(keyOnly(2, "minor"), keyOnly(5, "major"), f);
    const auto& k = of(vs, "key");
    CHECK(k.label == "mismatched" && k.findings.size() == 1 && count(k, FindingStage::Parse) == 1);
    CHECK(k.findings[0].expected == "D minor" && k.findings[0].actual == "F major" && k.findings[0].location == "plan header");
    CHECK(k.text() == "key: mismatched; parse: asked D minor, planned F major (plan header)");
    CHECK(oneStepReporter() != k.findings[0].stage);
    // Tempo and metre are unstated in both: no plan value, unknown.
    CHECK(of(vs, "tempo").label == "unknown" && of(vs, "metre").label == "unknown");
    return 0;
}

int realisationStage() {
    const Composition f = triadSong(5, 9, 0);  // F A C
    const auto vs = stagedFindings(keyOnly(2, "minor"), keyOnly(2, "minor"), f);
    const auto& k = of(vs, "key");
    CHECK(k.label == "mismatched" && k.findings.size() == 1 && count(k, FindingStage::Realisation) == 1);
    CHECK(k.findings[0].expected == "D minor" && k.findings[0].actual == "F major" && k.findings[0].evidence == "notes");
    CHECK(k.findings[0].location.rfind("song:", 0) == 0);
    CHECK(count(k, FindingStage::Parse) == 0 && !k.findings.empty());  // planted: none, or parse, rejected
    // Tempo: plan 120, song 100; metre: plan 3/4, song 4/4; brief agrees with the plan.
    FindingRequest plan;
    plan.tempo = 120;
    plan.metre = std::make_pair(3, 4);
    const auto tm = stagedFindings(plan, plan, triadSong(0, 4, 7, 100, 4, 4));
    const auto& t = of(tm, "tempo");
    const auto& m = of(tm, "metre");
    CHECK(t.label == "mismatched" && t.findings.size() == 1 && t.findings[0].stage == FindingStage::Realisation && t.findings[0].evidence == "event_map");
    CHECK(m.label == "mismatched" && m.findings.size() == 1 && m.findings[0].stage == FindingStage::Realisation && m.findings[0].actual == "4/4");
    // A brief tempo the plan misread is parse-stage only when the song follows the plan.
    FindingRequest asked;
    asked.tempo = 90;
    FindingRequest planned;
    planned.tempo = 100;
    const auto& t2 = of(stagedFindings(asked, planned, triadSong(0, 4, 7, 100)), "tempo");
    std::fprintf(stderr, "%s\n", t2.text().c_str());
    CHECK(t2.findings.size() == 1 && t2.findings[0].stage == FindingStage::Parse && t2.findings[0].expected == "90 BPM");
    return 0;
}

int coincidentalDefault() {
    const Composition c = triadSong(0, 4, 7);  // C E G
    const auto& k = of(stagedFindings(FindingRequest{}, keyOnly(0, "major"), c), "key");
    std::fprintf(stderr, "%s\n", k.text().c_str());
    CHECK(k.label == "coincidental default" && k.findings.empty() && k.asked.empty());
    CHECK(k.text() == "key: coincidental default (unknown from the brief; planned C major, realised C major)");
    CHECK(honouredWhenNotesMatch(true) && k.label != "honoured");  // planted: a matching default called honoured
    // Stated and matched: honoured.
    const auto& h = of(stagedFindings(keyOnly(0, "major"), keyOnly(0, "major"), c), "key");
    CHECK(h.label == "honoured" && h.text() == "key: honoured (asked C major, planned C major, realised C major)");
    // A relative minor is a different key.
    CHECK(of(stagedFindings(keyOnly(9, "minor"), keyOnly(0, "major"), c), "key").label == "mismatched");
    // Both stages wrong: brief D minor, plan F major, notes C major.
    const auto& both = of(stagedFindings(keyOnly(2, "minor"), keyOnly(5, "major"), c), "key");
    CHECK(both.findings.size() == 2 && both.findings[0].stage == FindingStage::Parse && both.findings[1].stage == FindingStage::Realisation);
    // Unstated with a mismatch: no coincidental label.
    const auto& um = of(stagedFindings(FindingRequest{}, keyOnly(5, "major"), c), "key");
    CHECK(um.label == "mismatched" && um.text().find("unknown from the brief") != std::string::npos);
    // No notes: not estimable, neither honoured nor coincidental.
    Composition empty;
    CHECK(of(stagedFindings(keyOnly(0, "major"), keyOnly(0, "major"), empty), "key").label == "not estimable");
    // MG-1054's own findings are unchanged by the staging (same request, same song, same JSON before and after).
    const std::string before = findingsJson(actualEventFindings(keyOnly(2, "minor"), c)).dump();
    (void)stagedFindings(keyOnly(2, "minor"), keyOnly(5, "major"), c);
    CHECK(findingsJson(actualEventFindings(keyOnly(2, "minor"), c)).dump() == before);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(staged_findings_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = parseStage();
    else if (which == "ac02") rc = realisationStage();
    else if (which == "ac03") rc = coincidentalDefault();
    else std::fprintf(stderr, "usage: staged_findings_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("staged_findings_check %s: OK\n", which.c_str());
    return rc;
}
