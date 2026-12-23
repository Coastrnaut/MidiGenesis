// MG-2376 (extends MG-214): form returns across instruments, open prechorus endings and labelled form estimates.
//   ac01 backlog.r8_103.ac01 a brief's theme_return is met when the coda restates the piano theme on strings.
//   ac02 backlog.r8_103.ac02 the form device `open` ends a prechorus away from the tonic (asserted on song.mid).
//   ac03 backlog.r8_103.ac03 the form review JSON labels its registry metric values as estimates.
// Planted faults (tasks.md PF-1..PF-4) were each applied by hand, seen to fail here and reverted.
// Fixtures are original: hand-built notes (ac01) and inline MGL plans (ac02, ac03), PPQ 96, 4/4. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace orch = mg::orch;
namespace mgl = mg::mgl;

namespace {

int g_failures = 0;
void expect(bool cond, const char* what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what);
        ++g_failures;
    }
}

// ---------------- ac01 fixtures ----------------
using Pat = std::vector<std::tuple<int, int, int>>;  // (eighth index from the section start, pitch, eighths)
const Pat kTheme = {{0, 60, 1}, {1, 62, 1}, {2, 64, 1}, {3, 65, 1}, {4, 67, 2}, {8, 65, 1}, {9, 64, 1}, {10, 62, 2}, {12, 60, 4}};
const Pat kOther = {{0, 72, 2}, {2, 71, 2}, {4, 69, 2}, {6, 67, 2}, {8, 69, 4}, {12, 71, 4}};
const Pat kBeat = {{0, 36, 1}, {2, 38, 1}, {4, 36, 1}, {6, 38, 1}, {8, 36, 1}, {10, 38, 1}, {12, 36, 1}, {14, 38, 1}};

Track makeTrack(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}
void place(Composition& c, Track& t, int bar0, const Pat& pat, int shift = 0) {
    const Tick eighth = c.timeMap.ppq() / 2;
    for (const auto& [o, pitch, d] : pat) {
        Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(bar0) + o * eighth;
        n.duration = d * eighth;
        n.pitch = pitch + shift;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    t.sortEvents();
}
// A (piano theme), B (piano other), coda (strings: the theme a fourth up, or other material; piano silent); drums
// play the same beat in every section.
Composition codaFixture(bool themeOnStrings, int themeShift = 5) {
    Composition c;
    c.timeMap = TimeMap(96);
    c.key = {0, "major"};
    c.sections = {{"A", "verse", 0, 2}, {"B", "bridge", 2, 2}, {"coda", "outro", 4, 2}};
    Track piano = makeTrack(c, "piano", TrackRole::Piano, 0);
    Track strings = makeTrack(c, "strings", TrackRole::Strings, 1);
    Track drums = makeTrack(c, "drums", TrackRole::Drums, kPercussionChannel);
    place(c, piano, 0, kTheme);
    place(c, piano, 2, kOther, -12);
    if (themeOnStrings) place(c, strings, 4, kTheme, themeShift);
    else place(c, strings, 4, kOther, -5);
    for (int b : {0, 2, 4}) place(c, drums, b, kBeat);
    c.tracks = {piano, strings, drums};
    return c;
}
Result<Json> adherenceOf(const std::string& briefText, const Composition& c) {
    auto b = analysis::adherenceBriefFromText(briefText);
    if (!b.ok()) return b.error();
    return analysis::briefAdherenceJson(b.value(), c);
}
const char* kBrief =
    R"({"schema":"midigenesis.brief/1","sections":[{"label":"A"},{"label":"B"},{"label":"coda","theme_return":"A"}]})";
const char* kBriefPlain = R"({"schema":"midigenesis.brief/1","sections":[{"label":"A"},{"label":"B"},{"label":"coda"}]})";

const Json* itemOf(const Json& doc, const std::string& constraint) {
    for (const auto& i : doc["structure"]["items"].asArray())
        if (i["constraint"].asString() == constraint) return &i;
    return nullptr;
}
double similarityIn(const std::string& actual) {
    const auto at = actual.find("similarity ");
    if (at != std::string::npos) return std::stod(actual.substr(at + 11));
    const auto sp = actual.rfind(' ');
    return sp == std::string::npos ? -1 : std::stod(actual.substr(sp + 1));
}

void ac01() {
    const Composition good = codaFixture(true);
    auto doc = adherenceOf(kBrief, good);
    expect(doc.ok(), "ac01 adherence runs");
    if (!doc.ok()) return;
    const Json* it = itemOf(doc.value(), "section.theme_return");
    expect(it != nullptr, "ac01 the theme_return item is reported");
    if (!it) return;
    const std::string actual = (*it)["actual"].asString();
    std::printf("ac01 met fixture: %s\n", actual.c_str());
    expect((*it)["satisfied"].asBool(), "ac01 the coda's return on strings is met");
    expect(!(*it)["hard"].asBool(), "ac01 the item is soft");
    expect((*it)["requested"].asString() == "return of A", "ac01 requested names the source section");
    expect(actual.rfind("returns on strings (from piano), similarity ", 0) == 0, "ac01 carrier strings, source piano");
    expect(similarityIn(actual) >= 0.8, "ac01 similarity >= 0.8");
    expect(actual.find("exact") == std::string::npos, "ac01 a transposed return is not exact");
    expect((*it)["region"]["section"].asString() == "coda", "ac01 region is the coda");

    // the same pitches on another instrument: met and exact (FR-003; converge 2026-12-22)
    auto same = adherenceOf(kBrief, codaFixture(true, 0));
    const Json* si = same.ok() ? itemOf(same.value(), "section.theme_return") : nullptr;
    expect(si && (*si)["satisfied"].asBool() && (*si)["actual"].asString().find(", exact") != std::string::npos,
           "ac01 an untransposed return on strings is exact");

    // an unrelated coda: not met, the best pair named
    auto bad = adherenceOf(kBrief, codaFixture(false));
    const Json* bi = bad.ok() ? itemOf(bad.value(), "section.theme_return") : nullptr;
    expect(bi && !(*bi)["satisfied"].asBool(), "ac01 an unrelated coda is not met");
    if (bi) {
        std::printf("ac01 unrelated fixture: %s\n", (*bi)["actual"].asString().c_str());
        expect((*bi)["actual"].asString().rfind("absent (best ", 0) == 0, "ac01 the miss names the best pair");
    }

    // refusals: unknown, the section itself, a later section (adherence.bad_request -> CLI exit 5)
    for (const char* text : {R"({"sections":[{"label":"A"},{"label":"B"},{"label":"coda","theme_return":"X"}]})",
                             R"({"sections":[{"label":"A"},{"label":"B"},{"label":"coda","theme_return":"coda"}]})",
                             R"({"sections":[{"label":"A","theme_return":"B"},{"label":"B"},{"label":"coda"}]})"}) {
        auto r = adherenceOf(text, good);
        expect(!r.ok() && r.error().code == "adherence.bad_request", "ac01 a label that is not an earlier section is refused");
        if (!r.ok()) expect(r.error().message.find("must name an earlier section") != std::string::npos, "ac01 refusal message");
    }

    // a brief without theme_return: no item, and every other item equals the theme_return brief's
    auto plain = adherenceOf(kBriefPlain, good);
    expect(plain.ok() && !itemOf(plain.value(), "section.theme_return"), "ac01 no field, no item");
    if (plain.ok()) {
        Json rest = Json::array();
        for (const auto& i : doc.value()["structure"]["items"].asArray())
            if (i["constraint"].asString() != "section.theme_return") rest.push(i);
        expect(rest.dump() == plain.value()["structure"]["items"].dump(), "ac01 the other items are unchanged by the field");
    }

    // parity with MG-214 on a single-track score: one pitched track, the similarity equals formSectionSimilarity
    {
        Composition one;
        one.timeMap = TimeMap(96);
        one.key = {0, "major"};
        one.sections = {{"A", "verse", 0, 2}, {"B", "bridge", 2, 2}, {"coda", "outro", 4, 2}};
        Track lead = makeTrack(one, "lead", TrackRole::Lead, 0);
        place(one, lead, 0, kTheme);
        place(one, lead, 2, kOther);
        Pat varied = kTheme;
        std::get<1>(varied[3]) = 64;
        std::get<1>(varied[7]) = 60;
        place(one, lead, 4, varied, 2);
        one.tracks = {lead};
        auto r = adherenceOf(kBrief, one);
        const Json* pi = r.ok() ? itemOf(r.value(), "section.theme_return") : nullptr;
        const auto ref = orch::formSectionSimilarity(one, "A", "coda");
        expect(pi && ref, "ac01 parity values exist");
        if (pi && ref) {
            const double mine = similarityIn((*pi)["actual"].asString());
            std::printf("ac01 parity: adherence %.4f, MG-214 %.4f\n", mine, *ref);
            expect(std::abs(mine - std::round(*ref * 10000.0) / 10000.0) < 1e-9, "ac01 single-track similarity equals MG-214");
        }
    }

    // 200 bars, 16 tracks: under one second
    {
        Composition big;
        big.timeMap = TimeMap(96);
        big.key = {0, "major"};
        big.sections = {{"A", "verse", 0, 100}, {"coda", "outro", 100, 100}};
        for (int t = 0; t < 16; ++t) {
            Track tr = makeTrack(big, "t" + std::to_string(t), t == 15 ? TrackRole::Drums : TrackRole::Lead, t == 15 ? kPercussionChannel : t % 9);
            for (int b = 0; b < 200; b += 2) place(big, tr, b, (b + t) % 4 == 0 ? kTheme : kOther, t);
            big.tracks.push_back(tr);
        }
        analysis::StructureRequest q;
        q.sections.resize(2);
        q.sections[0].label = "A";
        q.sections[1].label = "coda";
        q.sections[1].themeReturn = "A";
        const auto t0 = std::chrono::steady_clock::now();
        auto rep = analysis::evaluateStructureAdherence(q, big);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("ac01 200 bars x 16 tracks: %.3f s\n", s);
        expect(rep.ok(), "ac01 large score evaluates");
        expect(s < 1.0, "ac01 large score under 1 s");
    }
}

// ---------------- ac02 / ac03 fixtures ----------------
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Open prechorus\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
    "SECTION intro 2 BARS { ENERGY 0.3; HARMONY ch }\nSECTION verse 4 BARS { ENERGY 0.5; HARMONY vp }\n"
    "SECTION prechorus 4 BARS { ENERGY 0.6; HARMONY vp }\nSECTION chorus 4 BARS { ENERGY 0.8; HARMONY ch }\n"
    "HARMONY vp { I | vi | IV | I }\nHARMONY ch { IV | V | vi | I }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER E1..E3 }\n";

mgl::Project projectFrom(const mgl::Document& plan) {
    mgl::Project p;
    p.plan = plan;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) {
        std::fprintf(stderr, "compile failed\n");
        std::exit(1);
    }
    p.score = *c.composition;
    return p;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) {
        std::fprintf(stderr, "parse failed\n");
        std::exit(1);
    }
    return projectFrom(*r.document);
}
orch::FormResult propose(const mgl::Project& p, const std::string& device, const std::string& section) {
    orch::FormRequest q;
    q.device = device;
    q.section = section;
    return orch::proposeForm(orch::buildSnapshot(p, {}, 1, 0), q);
}
const Section* sectionOf(const Composition& c, const std::string& l) {
    for (const auto& s : c.sections)
        if (s.label == l) return &s;
    return nullptr;
}
using NoteKey = std::tuple<Tick, int, Tick, int>;
std::vector<NoteKey> notesIn(const Composition& c, const std::string& track, const Section& s) {
    std::vector<NoteKey> v;
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) v.push_back({n.start, n.pitch, n.duration, n.velocity});
    std::sort(v.begin(), v.end());
    return v;
}
// Lowest note of `track` starting in bar0 of a song.mid round trip of `c` (track names survive the SMF writer).
int lowestPitchClassInBar(const Composition& c, const std::string& track, int bar0) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return -1;
    midi::ImportReport rep;
    auto back = midi::smfToComposition(smf.value(), rep);
    if (!back.ok()) return -1;
    const Composition& r = back.value();
    const Tick a = r.timeMap.barToTick(bar0), b = r.timeMap.barToTick(bar0 + 1);
    int lo = 128;
    for (const auto& t : r.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) lo = std::min(lo, n.pitch);
    return lo == 128 ? -1 : lo % 12;
}

void ac02() {
    const mgl::Project base = projectFrom(std::string(kPlan));
    const int lastBar = 2 + 4 + 4 - 1;  // 0-based last bar of the prechorus
    const int before = lowestPitchClassInBar(base.score, "BASS", lastBar);
    std::printf("ac02 before: lowest bass pitch class in the prechorus's last bar %d\n", before);
    expect(before == 0, "ac02 the prechorus closes on the tonic before");

    auto r = propose(base, "open", "prechorus");
    if (!r.ok()) std::fprintf(stderr, "ac02 proposeForm: %s %s\n", r.error.code.c_str(), r.error.message.c_str());
    expect(r.ok() && r.candidates.size() == 1, "ac02 one open candidate");
    if (!r.ok() || r.candidates.empty() || !r.candidates[0].plan) return;
    const auto& cand = r.candidates[0];
    expect(cand.confirmed && cand.device == "open" && cand.strategy == "half_cadence", "ac02 confirmed half-cadence candidate");
    expect(cand.kind == orch::ChangeKind::PlanRevision, "ac02 a plan revision");
    expect(cand.id.rfind("form-1-open-s", 0) == 0, "ac02 candidate id");
    std::printf("ac02 %s\n", cand.rationale.c_str());

    const mgl::Project revised = projectFrom(*cand.plan);
    const int after = lowestPitchClassInBar(revised.score, "BASS", lastBar);
    std::printf("ac02 after: lowest bass pitch class in the prechorus's last bar %d\n", after);
    expect(after == 7, "ac02 song.mid: the prechorus's last bar sits on the dominant");
    for (const char* label : {"intro", "verse", "chorus"})
        for (const char* trk : {"LEAD", "BASS"}) {
            const Section* s0 = sectionOf(base.score, label);
            const Section* s1 = sectionOf(revised.score, label);
            expect(s0 && s1 && notesIn(base.score, trk, *s0) == notesIn(revised.score, trk, *s1), "ac02 notes outside the prechorus unchanged");
        }
    // the verse still uses the shared harmony, the prechorus its own copy
    for (const auto& s : cand.plan->sections) {
        if (s.name == "verse") expect(s.harmony.value_or("") == "vp", "ac02 the verse keeps the shared harmony");
        if (s.name == "prechorus") expect(s.harmony.value_or("") == "vp_open_prechorus", "ac02 the prechorus owns a copy");
    }

    // refusals
    auto again = propose(revised, "open", "prechorus");
    expect(!again.ok() && again.error.code == "orch.form.bad_request", "ac02 an already-open prechorus is refused");
    auto last = propose(base, "open", "chorus");
    expect(!last.ok() && last.error.code == "orch.form.bad_request", "ac02 the last section is refused");
    mgl::Project locked = base;
    for (auto& s : locked.score.sections)
        if (s.label == "prechorus") s.locked = true;
    auto lk = propose(locked, "open", "prechorus");
    expect(!lk.ok() && lk.error.code == "orch.form.locked", "ac02 a locked prechorus is refused");
    // converge 2026-12-22 (FR-008): a locked harmony bar at the prechorus's end, and a section without harmony
    mgl::Project barLocked = base;
    for (auto& h : barLocked.plan.harmonies)
        if (h.name == "vp") h.locks.push_back({4, 4});
    auto bl = propose(barLocked, "open", "prechorus");
    expect(!bl.ok() && bl.error.code == "orch.form.locked", "ac02 a locked last harmony bar is refused");
    mgl::Project noHarmony = base;
    for (auto& st : noHarmony.plan.sections)
        if (st.name == "prechorus") st.harmony = std::string("none_here");
    auto nh = propose(noHarmony, "open", "prechorus");
    expect(!nh.ok() && nh.error.code == "orch.form.bad_request" && nh.error.message.find("no harmony") != std::string::npos,
           "ac02 a section without harmony is refused");
    auto unk = propose(base, "bogus", "prechorus");
    expect(!unk.ok() && unk.error.message.find("climax, open") != std::string::npos, "ac02 the unknown-device message lists open");
}

void ac03() {
    const char* kLabel = "registry estimates (MG-273 metrics), not quality or listening";
    const mgl::Project p = projectFrom(std::string(kPlan));
    const auto rv = orch::analyseForm(orch::buildSnapshot(p, {}, 1, 0));
    const Json j = orch::formReviewToJson(rv);
    expect(j.contains("metrics_label") && j["metrics_label"].asString() == kLabel, "ac03 label present and exact");
    expect(!rv.metrics.empty(), "ac03 the fixture has known metrics");
    // the values are the registry's, unchanged
    std::size_t matched = 0;
    for (const auto& mv : analysis::computeAllMetrics(p.score)) {
        auto it = rv.metrics.find(mv.id);
        if (it == rv.metrics.end()) continue;
        ++matched;
        expect(!mv.unknown && std::abs(it->second - std::round(mv.value * 10000.0) / 10000.0) < 1e-12, "ac03 metric value equals the registry");
        expect(std::abs(j["metrics"][mv.id].asDouble() - it->second) < 1e-12, "ac03 JSON value equals the review value");
    }
    expect(matched == rv.metrics.size(), "ac03 every reported metric is a registry metric");
    // a review with no known metric still carries the label
    Composition empty;
    empty.timeMap = TimeMap(96);
    // no sections: the review stops at orch.form.no_sections, before any metric
    mgl::Project ep;
    ep.score = empty;
    const auto ev = orch::analyseForm(orch::buildSnapshot(ep, {}, 1, 0));
    const Json ej = orch::formReviewToJson(ev);
    std::printf("ac03 empty review: %zu metrics\n", ev.metrics.size());
    expect(ev.metrics.empty() && ev.error == "orch.form.no_sections", "ac03 a score without sections has no known metric");
    expect(ej.contains("metrics_label") && ej["metrics_label"].asString() == kLabel, "ac03 label present with no metrics");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2376_form_extensions_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") ac01();
    else if (mode == "ac02") ac02();
    else if (mode == "ac03") ac03();
    else {
        std::fprintf(stderr, "usage: mg2376_form_extensions_check ac01|ac02|ac03\n");
        return 2;
    }
    if (g_failures) {
        std::fprintf(stderr, "mg2376_form_extensions_check %s: %d failure(s)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("mg2376_form_extensions_check: OK\n");
    return 0;
}
