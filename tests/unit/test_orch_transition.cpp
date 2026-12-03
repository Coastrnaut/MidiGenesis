// MG-213 transition specialist: boundary analysis (energy change, pickups, fills, general pauses, harmonic connection,
// crossing notes), abrupt changes, harmonic gaps, hanging notes and out-of-range events; window-only bridges with the
// catalog transition strategies and the planned engine restored; locks, proposals through the MG-202 state and
// provider commentary. Fixtures are original inline MGL plans and hand-built notes (PPQ 96, 4/4 = 384 ticks per bar).
// The oracle in this file recounts window ranges and unchanged notes from note lists.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/transition_specialist.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Project projectFrom(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", describe(r.diagnostics).c_str());
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Transition fixture\"\nPPQ 96\nTEMPO 110\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\n"
    "SECTION B 4 BARS { ENERGY 0.8 }\nSECTION C 4 BARS { ENERGY 0.4 }\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
const char* kHand =
    "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS { ENERGY 0.2 }\nSECTION B 2 BARS { ENERGY 0.8 }\n"
    "TRACK LD { ROLE lead; REGISTER C5..C6 }\nTRACK DR { ROLE drums; CHANNEL 10 }\nTRACK PD { ROLE pad; SECTIONS A }\n";
constexpr Tick kBar = 384;
std::unique_ptr<orch::CompositionState> makeState(mgl::Project p) {
    auto r = orch::CompositionState::create(std::move(p));
    if (!r.ok()) qFatal("create: %s", r.error.message.c_str());
    return std::move(r.state);
}
void approveLock(orch::CompositionState& st, const orch::LockEdit& e) {
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    req.lockEdits = {e};
    auto s = st.stage(req);
    if (!s.ok()) qFatal("lock: %s", s.error.message.c_str());
    if (!st.approve({s.pending->id, s.pending->baseRevision, "user"}).ok()) qFatal("lock approve");
}
Track* trackOf(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, Tick dur = 96) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    t->notes.push_back(n);
    t->sortEvents();
}
void chord(mgl::Project& p, Tick start, const std::string& symbol, int root, std::vector<int> pcs) {
    ChordEvent e;
    e.start = start;
    e.duration = kBar;
    e.symbol = symbol;
    e.root = root;
    e.pitchClasses = std::move(pcs);
    p.score.chords.push_back(e);
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::TrFinding* find(const orch::TrReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
bool sameContent(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity && a.articulation == b.articulation;
}
std::vector<Note> sortedNotes(std::vector<Note> v) {
    std::sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
const mgl::TrackStmt* planTrack(const mgl::Document& d, const std::string& name) {
    for (const auto& t : d.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    return c;
}
ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
std::string why(const orch::TrResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
// Independent oracle for SC-001: window notes in [ws, we), inside lo..hi; every note outside the window unchanged.
std::string oracleProblem(const Composition& before, const Composition& after, const std::string& trk, Tick ws, Tick we, int lo, int hi) {
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        std::vector<Note> a, b;
        for (const auto& n : before.tracks[i].notes)
            if (before.tracks[i].name != trk || n.start < ws || n.start >= we) a.push_back(n);
        for (const auto& n : after.tracks[i].notes) {
            if (after.tracks[i].name == trk && n.start >= ws && n.start < we) {
                if (n.end() > we) return "window note ends after the boundary";
                if (n.pitch < lo || n.pitch > hi) return "window pitch " + std::to_string(n.pitch);
                if (n.velocity < 1 || n.velocity > 127) return "velocity";
                continue;
            }
            b.push_back(n);
        }
        a = sortedNotes(a);
        b = sortedNotes(b);
        if (a.size() != b.size() || !std::equal(a.begin(), a.end(), b.begin(), sameContent)) return "notes outside the window changed in " + before.tracks[i].name;
    }
    return {};
}
}  // namespace

class TestOrchTransition : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void deviceNames();
    void boundariesListed();
    void abruptAndFill();
    void pickupAndSilence();
    void harmonicConnection();
    void hangingAndOutOfRange();
    void noBoundaries();
    void candidatesInRange();
    void fillConfirmed();
    void pickupConfirmed();
    void deterministicDistinct();
    void metricsReported();
    void badRequests();
    void lockedNotesSurvive();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchTransition::roleProfile() {
    const auto* p = orch::findRoleProfile("transition_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchTransition::deviceNames() {
    for (auto d : {orch::TrDevice::Pickup, orch::TrDevice::Fill, orch::TrDevice::Harmonic, orch::TrDevice::Silence, orch::TrDevice::Thinning,
                   orch::TrDevice::Sweep, orch::TrDevice::Ramp}) {
        QCOMPARE(*orch::trDeviceFromName(orch::trDeviceName(d)), d);
        QCOMPARE(*orch::trDeviceOfStrategy(orch::trDeviceStrategy(d)), d);
    }
    QCOMPARE(orch::trDeviceStrategy(orch::TrDevice::Fill), std::string("tr_drum_fill"));
    QCOMPARE(orch::trDeviceStrategy(orch::TrDevice::Pickup), std::string("tr_motif_pickup"));
    QVERIFY(!orch::trDeviceFromName("swing").has_value());
}

void TestOrchTransition::boundariesListed() {
    const auto r = orch::analyseTransitions(snap(projectFrom(kFixture)));
    QVERIFY2(r.error.empty(), r.error.c_str());
    QCOMPARE(r.boundaries.size(), std::size_t(2));
    QCOMPARE(r.boundaries[0].bar, 5);
    QCOMPARE(r.boundaries[0].from, std::string("A"));
    QCOMPARE(r.boundaries[0].to, std::string("B"));
    QVERIFY(std::abs(r.boundaries[0].energyChange - 0.5) < 1e-9);
    QCOMPARE(r.boundaries[1].bar, 9);
    QVERIFY(std::abs(r.boundaries[1].energyChange + 0.4) < 1e-9);
    QCOMPARE(r.boundaries[0].tick, 4 * kBar);
    QVERIFY(r.boundaries[0].connection != "unknown");  // the plan has harmony
}

void TestOrchTransition::abruptAndFill() {
    auto p = projectFrom(kHand);
    for (int b = 0; b < 4; ++b) put(p, "LD", b * kBar, 72, kBar);  // whole notes: no pickup, no pause
    const auto r = orch::analyseTransitions(snap(p));
    const auto* f = find(r, "tr.abrupt", 3);
    QVERIFY2(f, r.summary.c_str());
    QCOMPARE(f->boundary, std::string("A->B"));
    QVERIFY(f->explanation.find("Bar 3") != std::string::npos);
    // a tom fill in the last bar before the boundary
    for (int k = 0; k < 4; ++k) put(p, "DR", k * 96, 36);
    for (int k = 0; k < 8; ++k) put(p, "DR", kBar + k * 48, k < 4 ? 38 : 45, 48);
    const auto r2 = orch::analyseTransitions(snap(p));
    QVERIFY(contains(r2.boundaries.front().fillTracks, "DR"));
    QVERIFY(!find(r2, "tr.abrupt"));
}

void TestOrchTransition::pickupAndSilence() {
    auto p = projectFrom(kHand);
    put(p, "LD", 0, 72, kBar);
    put(p, "LD", 2 * kBar - 96, 74, 96);  // pickup in the last beat
    put(p, "LD", 2 * kBar, 76, kBar);     // arrival
    const auto r = orch::analyseTransitions(snap(p));
    const auto& b = r.boundaries.front();
    QVERIFY(contains(b.pickupTracks, "LD"));
    QVERIFY(b.silence);  // nothing sounds from tick 384 to 672
    QVERIFY(!find(r, "tr.abrupt"));
    // without the gap there is no general pause
    auto q = projectFrom(kHand);
    put(q, "LD", 0, 72, 2 * kBar);
    put(q, "LD", 2 * kBar, 76, kBar);
    const auto r2 = orch::analyseTransitions(snap(q));
    QVERIFY(!r2.boundaries.front().silence);
    QVERIFY(r2.boundaries.front().pickupTracks.empty());
}

void TestOrchTransition::harmonicConnection() {
    struct Case { const char* a; int ra; std::vector<int> pa; const char* b; int rb; std::vector<int> pb; const char* want; };
    const std::vector<Case> cases = {
        {"G", 7, {7, 11, 2}, "C", 0, {0, 4, 7}, "dominant"},
        {"C", 0, {0, 4, 7}, "F#m", 6, {6, 9, 1}, "none"},
        {"C", 0, {0, 4, 7}, "Am", 9, {9, 0, 4}, "common_tone"},
    };
    for (const auto& k : cases) {
        auto p = projectFrom(kHand);
        put(p, "LD", 0, 72, 4 * kBar);
        chord(p, kBar, k.a, k.ra, k.pa);
        chord(p, 2 * kBar, k.b, k.rb, k.pb);
        const auto r = orch::analyseTransitions(snap(p));
        QCOMPARE(r.boundaries.front().connection, std::string(k.want));
        QCOMPARE(r.boundaries.front().chordBefore, std::string(k.a));
        QCOMPARE(r.boundaries.front().chordAfter, std::string(k.b));
        const auto* gap = find(r, "tr.harmonic_gap", 3);
        QCOMPARE(gap != nullptr, std::string(k.want) == "none");
        if (gap) QCOMPARE(gap->severity, orch::FindingSeverity::Info);
    }
    auto p = projectFrom(kHand);
    put(p, "LD", 0, 72, 4 * kBar);
    QCOMPARE(orch::analyseTransitions(snap(p)).boundaries.front().connection, std::string("unknown"));
}

void TestOrchTransition::hangingAndOutOfRange() {
    auto p = projectFrom(kHand);
    put(p, "LD", 0, 72, 4 * kBar);
    put(p, "PD", 2 * kBar - 168, 60, 300);  // held across the boundary; PD does not play in B
    put(p, "LD", 2 * kBar - 48, 60, 48);    // below C5 near the boundary
    put(p, "DR", 2 * kBar - 24, 30, 24);    // not a GM percussion key
    put(p, "LD", 4 * kBar - 36, 79, 200);   // runs past the end of the score
    const auto r = orch::analyseTransitions(snap(p));
    const auto* h = find(r, "tr.hanging_note", 3);
    QVERIFY(h && contains(h->tracks, "PD"));
    QCOMPARE(r.boundaries.front().crossing, 2);  // the PD note and the long LD note
    int ranges = 0;
    std::set<int> pitches;
    for (const auto& f : r.findings)
        if (f.code == "tr.out_of_range") {
            ++ranges;
            pitches.insert(f.pitch);
        }
    QCOMPARE(ranges, 3);
    QVERIFY(pitches.count(60) && pitches.count(30) && pitches.count(79));
}

void TestOrchTransition::noBoundaries() {
    const auto r = orch::analyseTransitions(snap(projectFrom("MGL 1\nPPQ 96\nKEY C_MAJOR\nSECTION A 2 BARS\nTRACK LD { ROLE lead }\n")));
    QCOMPARE(r.error, std::string("orch.tr.no_boundaries"));
}

void TestOrchTransition::candidatesInRange() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::TrRequest req;
    req.into = "B";
    req.track = "LEAD";
    req.candidates = 6;
    const auto res = orch::proposeTransitions(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    std::set<std::string> strategies;
    for (const auto& cand : res.candidates) {
        strategies.insert(cand.strategy);
        QCOMPARE(cand.windowStart, 3 * kBar);
        QCOMPARE(cand.windowEnd, 4 * kBar);
        QCOMPARE(cand.outOfRange, 0);
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const auto problem = oracleProblem(s->project.score, copy.score, "LEAD", 3 * kBar, 4 * kBar, 72, 84);
        QVERIFY2(problem.empty(), (cand.strategy + ": " + problem).c_str());
        QCOMPARE(*planTrack(copy.plan, "LEAD")->engine, std::string("contour_arch"));  // planned engine restored
        QCOMPARE(track(copy.score, "LEAD")->engine, std::string("contour_arch"));
    }
    QVERIFY(strategies.size() >= 2);
}

void TestOrchTransition::fillConfirmed() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::TrRequest req;
    req.into = "B";
    req.track = "DRUMS";
    req.device = "fill";
    req.candidates = 2;
    const auto res = orch::proposeTransitions(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.confirmed);
        QCOMPARE(cand.strategy, std::string("tr_drum_fill"));
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        QVERIFY(oracleProblem(s->project.score, copy.score, "DRUMS", 3 * kBar, 4 * kBar, 35, 81).empty());
        const auto r = orch::analyseTransitions(snap(copy));
        QVERIFY(contains(r.boundaries.front().fillTracks, "DRUMS"));
    }
}

void TestOrchTransition::pickupConfirmed() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    orch::TrRequest req;
    req.into = "B";
    req.track = "LEAD";
    req.device = "pickup";
    req.candidates = 2;
    const auto res = orch::proposeTransitions(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        QVERIFY(cand.confirmed);
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto r = orch::analyseTransitions(snap(copy));
        QVERIFY(contains(r.boundaries.front().pickupTracks, "LEAD"));
    }
}

void TestOrchTransition::deterministicDistinct() {
    auto st = makeState(projectFrom(kFixture));
    orch::TrRequest req;
    req.into = "B";
    req.track = "LEAD";
    req.candidates = 4;
    const auto a = orch::proposeTransitions(*st->current(), req);
    const auto b = orch::proposeTransitions(*st->current(), req);
    QVERIFY2(a.ok() && a.candidates.size() >= 2, why(a).c_str());
    QCOMPARE(a.candidates.size(), b.candidates.size());
    auto events = [](const std::vector<Note>& v) {
        std::set<std::pair<Tick, int>> s;
        for (const auto& n : v) s.insert({n.start, n.pitch});
        return s;
    };
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        QVERIFY(a.candidates[i].notes == b.candidates[i].notes);
        for (std::size_t j = 0; j < i; ++j) {
            const auto x = events(a.candidates[i].notes), y = events(a.candidates[j].notes);
            std::set<std::pair<Tick, int>> u = x;
            u.insert(y.begin(), y.end());
            std::size_t inter = 0;
            for (const auto& e : x) inter += y.count(e);
            QVERIFY(1.0 - static_cast<double>(inter) / u.size() >= orch::kMinTrDistance - 1e-9);
        }
    }
}

void TestOrchTransition::metricsReported() {
    auto st = makeState(projectFrom(kFixture));
    orch::TrRequest req;
    req.into = "B";
    req.track = "LEAD";
    req.candidates = 1;
    const auto res = orch::proposeTransitions(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto& m = res.candidates.front().metrics;
    QVERIFY(m.count("longform.transition_smoothness"));
    for (const auto& [id, v] : m) QVERIFY(v >= 0 && v <= 1);
}

void TestOrchTransition::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::TrRequest r) { return orch::proposeTransitions(*s, r).error.code; };
    orch::TrRequest ok;
    ok.into = "B";
    ok.track = "LEAD";
    auto r = ok;
    r.into = "A";  // no boundary before the first section
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r.into = "Z";
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.device = "swing";
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.device = "fill";  // a drum strategy for the lead
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.track = "DRUMS";
    r.device = "pickup";
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    r = ok;
    r.strategies = {"bass_walking"};
    QCOMPARE(code(r), std::string("orch.tr.bad_request"));
    auto over = makeState(projectFrom(
        "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nSECTION B 2 BARS\nHARMONY { C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE lead; IN A { ENGINE contour_wave } }\n"));
    QCOMPARE(orch::proposeTransitions(*over->current(), ok).error.code, std::string("orch.tr.bad_request"));
}

void TestOrchTransition::lockedNotesSurvive() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c0 = st->current()->project.score;
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "LEAD")->notes)
        if (n.start >= 3 * kBar && n.start < 4 * kBar && ids.empty()) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    orch::LockEdit e;
    e.target = orch::LockTarget::Note;
    e.noteId = ids.front();
    approveLock(*st, e);
    const auto s = st->current();
    std::vector<Note> locked;
    for (const auto& n : track(s->project.score, "LEAD")->notes)
        if (n.locked) locked.push_back(n);
    orch::TrRequest req;
    req.into = "B";
    req.track = "LEAD";
    const auto res = orch::proposeTransitions(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "LEAD")->notes;
        for (const auto& n : locked) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
    auto staged = st->stage(orch::transitionProposal(*s, res.candidates.front()));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "LEAD")->notes;
    for (const auto& n : locked) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchTransition::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "LEAD" : "A";  // the section holding the window
        approveLock(*st, e);
        orch::TrRequest req;
        req.into = "B";
        req.track = "LEAD";
        const auto r = orch::proposeTransitions(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.tr.locked"));
        QVERIFY(r.candidates.empty());
    }
}

void TestOrchTransition::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::TrRequest req;
    req.into = "C";
    req.track = "LEAD";
    const auto res = orch::proposeTransitions(*before, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    const auto& cand = res.candidates.front();
    QCOMPARE(cand.windowStart, 7 * kBar);
    const auto prop = orch::transitionProposal(*before, cand);
    QCOMPARE(prop.author, std::string("transition_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    std::vector<Note> after;
    for (const auto& n : track(c.snapshot->project.score, "LEAD")->notes)
        if (n.start >= 7 * kBar && n.start < 8 * kBar) after.push_back(n);
    after = sortedNotes(after);
    const auto want = sortedNotes(cand.notes);
    QCOMPARE(after.size(), want.size());
    for (std::size_t i = 0; i < after.size(); ++i) QVERIFY(sameContent(after[i], want[i]));
}

void TestOrchTransition::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analyseTransitions(*st->current());
    QVERIFY(offline.error.empty());
    {
        ai::ScriptedModelProvider mock("scripted-tr", mockCaps(), {okText(R"({"commentary":"The rise into B needs a fill or pickup."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseTransitions(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("The rise into B needs a fill or pickup."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-tr", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseTransitions(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::transitionReviewToJson(offline).dump(), orch::transitionReviewToJson(orch::analyseTransitions(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_transition, TestOrchTransition)
#include "test_orch_transition.moc"
