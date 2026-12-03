// MG-211 orchestrator role: instrument resolution and constraints (range, polyphony, articulation), per-section role
// balance (foreground, harmony, bass, rhythm), crowding, missing foreground, masking and doubling, recoloured and
// re-textured candidates from the catalog orchestration, idiom and voice-leading strategies, locks, proposals through
// the MG-202 state and provider commentary. Fixtures are original inline MGL plans and hand-built notes (PPQ 96, 4/4 =
// 384 ticks per bar). The oracle uses literal instrument values (strings 28..103 x8, violin 55..103 x2).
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
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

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
    "MGL 1\nCOMPOSITION \"Orchestrator fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK STRINGS { ENGINE ot_register_partition; ROLE strings; REGISTER G3..G5 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
std::string hand(const std::string& tracks) { return "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n" + tracks; }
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
void put(mgl::Project& p, const std::string& name, Tick start, int pitch, Tick dur = 96, Articulation a = Articulation::Normal) {
    Track* t = trackOf(p.score, name);
    if (!t) qFatal("no track %s", name.c_str());
    Note n;
    n.id = p.score.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.articulation = a;
    t->notes.push_back(n);
    t->sortEvents();
}
void melody(mgl::Project& p, const std::string& name, const std::vector<int>& pitches, Tick step = 96) {
    for (std::size_t i = 0; i < pitches.size(); ++i) put(p, name, static_cast<Tick>(i) * step, pitches[i], step);
}
orch::Snapshot snap(const mgl::Project& p) { return orch::buildSnapshot(p, {}, 1, 0); }
const orch::OrcFinding* find(const orch::OrcReview& r, const std::string& code, int bar = -1) {
    for (const auto& f : r.findings)
        if (f.code == code && (bar < 0 || f.bar == bar)) return &f;
    return nullptr;
}
int warnings(const orch::OrcReview& r) {
    return static_cast<int>(std::count_if(r.findings.begin(), r.findings.end(), [](const orch::OrcFinding& f) { return f.severity != orch::FindingSeverity::Info; }));
}
const orch::OrcAssignment* assignment(const orch::OrcReview& r, const std::string& t) {
    for (const auto& a : r.assignments)
        if (a.track == t) return &a;
    return nullptr;
}
// Oracle: highest number of notes sounding at an onset.
int polyphony(const std::vector<Note>& ns) {
    int best = 0;
    for (const auto& n : ns) {
        int k = 0;
        for (const auto& m : ns) k += (m.start <= n.start && m.end() > n.start) ? 1 : 0;
        best = std::max(best, k);
    }
    return best;
}
double median(std::vector<int> v) {
    std::sort(v.begin(), v.end());
    if (v.empty()) return 0;
    return v.size() % 2 ? v[v.size() / 2] : (v[v.size() / 2 - 1] + v[v.size() / 2]) / 2.0;
}
std::vector<Note> inRange(const Composition& c, const std::string& name, Tick s0, Tick s1) {
    std::vector<Note> out;
    for (const auto& n : track(c, name)->notes)
        if (n.start >= s0 && n.start < s1) out.push_back(n);
    return out;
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
std::string why(const orch::OrcResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.dropped) s += "\n  " + d;
    return s;
}
}  // namespace

class TestOrchOrchestrator : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void layersAndResolution();
    void instrumentFindings();
    void balanceFindings();
    void balancedArrangement();
    void noTracks();
    void candidatesRespectInstrument();
    void recolourViolin();
    void doublingRequested();
    void metricsReported();
    void deterministicDistinct();
    void badRequests();
    void lockedNotesSurvive();
    void lockedRefused();
    void proposalThroughState();
    void providerCommentary();
};

void TestOrchOrchestrator::roleProfile() {
    const auto* p = orch::findRoleProfile("orchestrator");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchOrchestrator::layersAndResolution() {
    auto p = projectFrom(hand("TRACK VLN { ROLE strings; INSTRUMENT violin }\nTRACK LD { ROLE lead }\nTRACK CEL { ROLE strings; PROGRAM 42 }\n"
                              "TRACK PAD { ROLE pad; PROGRAM 0 }\nTRACK BS { ROLE bass }\nTRACK DR { ROLE drums; CHANNEL 10 }\n"));
    for (const char* t : {"VLN", "LD", "CEL", "PAD", "BS", "DR"}) put(p, t, 0, 60);
    const auto r = orch::analyseOrchestration(snap(p));
    QVERIFY2(r.error.empty(), r.error.c_str());
    const auto* vln = assignment(r, "VLN");
    QVERIFY(vln && vln->instrument == "violin" && vln->source == "plan" && vln->low == 55 && vln->high == 103 && vln->maxPolyphony == 2);
    const auto* cel = assignment(r, "CEL");
    QVERIFY(cel && cel->instrument == "cello" && cel->source == "program");
    const auto* pad = assignment(r, "PAD");
    QVERIFY(pad && pad->instrument == "synth_pad" && pad->source == "role_default");
    QCOMPARE(assignment(r, "LD")->layer, orch::OrcLayer::Foreground);
    QCOMPARE(assignment(r, "VLN")->layer, orch::OrcLayer::Harmony);
    QCOMPARE(assignment(r, "BS")->layer, orch::OrcLayer::Bass);
    QCOMPARE(assignment(r, "DR")->layer, orch::OrcLayer::Rhythm);
    QCOMPARE(assignment(r, "DR")->source, std::string("rhythm"));
    QCOMPARE(orch::orchestraLayerName(orch::OrcLayer::Foreground), std::string("foreground"));
    QCOMPARE(r.sections.size(), std::size_t(1));
    const auto& s = r.sections.front();
    QCOMPARE(s.foreground, 1);
    QCOMPARE(s.harmony, 3);
    QCOMPARE(s.bass, 1);
    QCOMPARE(s.rhythm, 1);
    QCOMPARE(s.active.size(), std::size_t(6));
}

void TestOrchOrchestrator::instrumentFindings() {
    auto p = projectFrom(hand("TRACK VLN { ROLE strings; INSTRUMENT violin }\nTRACK LD { ROLE lead; INSTRUMENT synth_lead }\nTRACK PAD { ROLE pad; INSTRUMENT synth_pad }\n"));
    put(p, "VLN", 384, 50);  // bar 2: below the violin's 55
    put(p, "VLN", 0, 67);
    put(p, "LD", 768, 72);   // bar 3: three notes at once on a two-note synth lead
    put(p, "LD", 768, 76);
    put(p, "LD", 768, 79);
    put(p, "PAD", 1152, 48, 96, Articulation::Staccato);  // bar 4: staccato on a sustained pad
    const auto r = orch::analyseOrchestration(snap(p));
    const auto* range = find(r, "orc.range", 2);
    QVERIFY(range && range->tracks == std::vector<std::string>{"VLN"} && range->pitch == 50);
    QVERIFY(range->explanation.find("Bar 2") != std::string::npos);
    const auto* poly = find(r, "orc.polyphony", 3);
    QVERIFY(poly && poly->tracks == std::vector<std::string>{"LD"});
    const auto* art = find(r, "orc.articulation", 4);
    QVERIFY(art && art->tracks == std::vector<std::string>{"PAD"});
    for (const auto& f : r.findings) QCOMPARE(f.section, std::string("A"));
}

void TestOrchOrchestrator::balanceFindings() {
    {  // three foreground tracks
        auto p = projectFrom(hand("TRACK L1 { ROLE lead }\nTRACK L2 { ROLE winds }\nTRACK L3 { ROLE brass }\n"));
        melody(p, "L1", {84, 86});
        melody(p, "L2", {72, 74});
        melody(p, "L3", {60, 62});
        const auto r = orch::analyseOrchestration(snap(p));
        const auto* f = find(r, "orc.crowded_foreground", 1);
        QVERIFY(f && f->tracks.size() == 3 && f->severity == orch::FindingSeverity::Warning);
        QCOMPARE(r.sections.front().foreground, 3);
    }
    {  // a pad in the lead's register
        auto p = projectFrom(hand("TRACK LD { ROLE lead }\nTRACK PAD { ROLE pad }\n"));
        melody(p, "LD", {72, 72, 74, 72});
        melody(p, "PAD", {71, 72, 73});
        const auto r = orch::analyseOrchestration(snap(p));
        const auto* f = find(r, "orc.masking", 1);
        QVERIFY(f && f->severity == orch::FindingSeverity::Warning);
        QVERIFY(std::find(f->tracks.begin(), f->tracks.end(), "PAD") != f->tracks.end());
        QVERIFY(std::find(f->tracks.begin(), f->tracks.end(), "LD") != f->tracks.end());
    }
    {  // an octave doubling is informational
        auto p = projectFrom(hand("TRACK LD { ROLE lead }\nTRACK VLN { ROLE strings; INSTRUMENT violin }\n"));
        melody(p, "LD", {72, 74, 76, 77});
        melody(p, "VLN", {60, 62, 64, 65});
        const auto r = orch::analyseOrchestration(snap(p));
        const auto* f = find(r, "orc.doubling", 1);
        QVERIFY(f && f->severity == orch::FindingSeverity::Info);
        QVERIFY(!find(r, "orc.masking"));
    }
    {  // no foreground
        auto p = projectFrom(hand("TRACK PAD { ROLE pad }\nTRACK BS { ROLE bass }\n"));
        melody(p, "PAD", {60, 64});
        melody(p, "BS", {36, 43});
        const auto r = orch::analyseOrchestration(snap(p));
        const auto* f = find(r, "orc.no_foreground", 1);
        QVERIFY(f && f->severity == orch::FindingSeverity::Info);
    }
}

void TestOrchOrchestrator::balancedArrangement() {
    auto p = projectFrom(hand("TRACK LD { ROLE lead }\nTRACK PAD { ROLE pad }\nTRACK BS { ROLE bass }\n"));
    melody(p, "LD", {72, 74, 76, 79, 77, 76, 74, 72});
    put(p, "PAD", 0, 60, 768);
    put(p, "PAD", 0, 64, 768);
    put(p, "PAD", 0, 67, 768);
    melody(p, "BS", {36, 43, 36, 43}, 192);
    const auto r = orch::analyseOrchestration(snap(p));
    QCOMPARE(warnings(r), 0);
    QVERIFY(!find(r, "orc.doubling"));
    const auto& s = r.sections.front();
    QCOMPARE(s.maxVoices, 5);
    QCOMPARE(s.lowest, 36);
    QCOMPARE(s.highest, 79);
}

void TestOrchOrchestrator::noTracks() {
    auto p = projectFrom(hand("TRACK DR { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n"));
    QCOMPARE(orch::analyseOrchestration(snap(p)).error, std::string("orch.orc.no_tracks"));
}

void TestOrchOrchestrator::candidatesRespectInstrument() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(4), s1 = c.timeMap.barToTick(8);
    const auto before = orch::analyseOrchestration(*s);
    int fgBefore = -1;
    for (const auto& sec : before.sections)
        if (sec.section == "B") fgBefore = sec.foreground;
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.candidates = 6;
    const auto res = orch::proposeOrchestration(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    QCOMPARE(res.instrument.instrument, std::string("strings"));
    std::vector<int> lead;
    for (const auto& n : inRange(c, "LEAD", s0, s1)) lead.push_back(n.pitch);
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const auto notes = inRange(copy.score, "STRINGS", s0, s1);
        QCOMPARE(notes.size(), cand.notes.size());
        std::vector<int> pitches;
        for (const auto& n : notes) {
            QVERIFY2(n.pitch >= 28 && n.pitch <= 103, cand.strategy.c_str());
            pitches.push_back(n.pitch);
        }
        QVERIFY(polyphony(notes) <= 8);
        QVERIFY(std::abs(median(pitches) - median(lead)) > 3);  // no masking of the lead
        const auto after = orch::analyseOrchestration(snap(copy));
        for (const auto& sec : after.sections)
            if (sec.section == "B") QCOMPARE(sec.foreground, fgBefore);
        for (const auto& f : after.findings)
            if (f.section == "B" && f.severity != orch::FindingSeverity::Info)
                QVERIFY2(std::find(f.tracks.begin(), f.tracks.end(), "STRINGS") == f.tracks.end(), f.explanation.c_str());
        QVERIFY(!cand.doublesForeground);
    }
}

void TestOrchOrchestrator::recolourViolin() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto& c = s->project.score;
    const Tick s0 = c.timeMap.barToTick(0), s1 = c.timeMap.barToTick(4);
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.instrument = "violin";
    req.candidates = 3;
    const auto res = orch::proposeOrchestration(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    QCOMPARE(res.instrument.instrument, std::string("violin"));
    for (const auto& cand : res.candidates) {
        QCOMPARE(cand.program, 40);
        const auto& ops = cand.transaction.ops;
        QVERIFY(std::any_of(ops.begin(), ops.end(), [](const mgl::TxOp& o) { return o.kind == mgl::TxOpKind::AdjustTrack && o.program && *o.program == 40; }));
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        QCOMPARE(track(copy.score, "STRINGS")->program, 40);
        const auto notes = inRange(copy.score, "STRINGS", s0, s1);
        for (const auto& n : notes) QVERIFY(n.pitch >= 55 && n.pitch <= 103);
        QVERIFY(polyphony(notes) <= 2);
        // after recolouring, the review resolves the violin by program
        const auto review = orch::analyseOrchestration(snap(copy));
        const auto* a = assignment(review, "STRINGS");
        QVERIFY2(a && a->instrument == "violin", (review.error + " " + (a ? a->instrument + "/" + a->source : std::string("none"))).c_str());
    }
}

void TestOrchOrchestrator::doublingRequested() {
    auto st = makeState(projectFrom(kFixture));
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.candidates = 8;
    const auto strict = orch::proposeOrchestration(*st->current(), req);
    for (const auto& c : strict.candidates) QVERIFY(!c.doublesForeground);
    req.allowDoubling = true;
    const auto loose = orch::proposeOrchestration(*st->current(), req);
    QVERIFY2(loose.ok(), why(loose).c_str());
    QVERIFY(loose.candidates.size() >= strict.candidates.size());
    for (const auto& d : strict.dropped)
        if (d.find("doubles the foreground") != std::string::npos) {
            const std::string tag = d.substr(0, d.find(':'));
            for (const auto& l : loose.dropped) QVERIFY(l.rfind(tag + ": doubles", 0) != 0);
        }
}

void TestOrchOrchestrator::metricsReported() {
    auto st = makeState(projectFrom(kFixture));
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "A";
    req.candidates = 1;
    const auto res = orch::proposeOrchestration(*st->current(), req);
    QVERIFY2(res.ok(), why(res).c_str());
    const auto& m = res.candidates.front().metrics;
    QVERIFY(m.count("arrangement.register_collisions"));
    QVERIFY(m.count("texture.register_occupancy"));
    for (const auto& [id, v] : m) QVERIFY(v >= 0 && v <= 1);
}

void TestOrchOrchestrator::deterministicDistinct() {
    auto st = makeState(projectFrom(kFixture));
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "B";
    req.candidates = 4;
    const auto a = orch::proposeOrchestration(*st->current(), req);
    const auto b = orch::proposeOrchestration(*st->current(), req);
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
            QVERIFY(1.0 - static_cast<double>(inter) / u.size() >= orch::kMinOrcDistance - 1e-9);
        }
    }
}

void TestOrchOrchestrator::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    auto code = [&](orch::OrcRequest r) { return orch::proposeOrchestration(*s, r).error.code; };
    orch::OrcRequest ok;
    ok.track = "STRINGS";
    ok.section = "A";
    auto r = ok;
    r.track = "NOPE";
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.track = "DRUMS";
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.section = "Z";
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.instrument = "kazoo";
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.instrument = "trumpet";  // brass family, not strings
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.candidates = 0;
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r.candidates = 9;
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.strategies = {"bass_walking"};
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
    r = ok;
    r.track = "BASS";  // no orchestration, idiom or voice-leading strategy supports the bass role
    QCOMPARE(code(r), std::string("orch.orc.bad_request"));
}

void TestOrchOrchestrator::lockedNotesSurvive() {
    auto st = makeState(projectFrom(kFixture));
    const auto& c0 = st->current()->project.score;
    const Tick b5 = c0.timeMap.barToTick(4), b6 = c0.timeMap.barToTick(5);
    std::vector<StableId> ids;
    for (const auto& n : track(c0, "STRINGS")->notes)
        if (n.start >= b5 && n.start < b6) ids.push_back(n.id);
    QVERIFY(!ids.empty());
    for (auto id : ids) {
        orch::LockEdit e;
        e.target = orch::LockTarget::Note;
        e.noteId = id;
        approveLock(*st, e);
    }
    const auto s = st->current();
    std::vector<Note> locked;
    for (const auto& n : track(s->project.score, "STRINGS")->notes)
        if (n.locked) locked.push_back(n);
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "B";
    const auto res = orch::proposeOrchestration(*s, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& notes = track(copy.score, "STRINGS")->notes;
        for (const auto& n : locked) QVERIFY(std::find(notes.begin(), notes.end(), n) != notes.end());
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    }
    auto staged = st->stage(orch::orchestrationProposal(*s, res.candidates.front()));
    QVERIFY(staged.ok());
    auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& after = track(c.snapshot->project.score, "STRINGS")->notes;
    for (const auto& n : locked) QVERIFY(std::find(after.begin(), after.end(), n) != after.end());
}

void TestOrchOrchestrator::lockedRefused() {
    for (const auto target : {orch::LockTarget::Track, orch::LockTarget::Section}) {
        auto st = makeState(projectFrom(kFixture));
        orch::LockEdit e;
        e.target = target;
        e.name = target == orch::LockTarget::Track ? "STRINGS" : "A";
        approveLock(*st, e);
        orch::OrcRequest req;
        req.track = "STRINGS";
        req.section = "A";
        const auto r = orch::proposeOrchestration(*st->current(), req);
        QCOMPARE(r.error.code, std::string("orch.orc.locked"));
        QVERIFY(r.candidates.empty());
    }
}

void TestOrchOrchestrator::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    orch::OrcRequest req;
    req.track = "STRINGS";
    req.section = "A";
    const auto res = orch::proposeOrchestration(*before, req);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    const auto& cand = res.candidates.front();
    const auto prop = orch::orchestrationProposal(*before, cand);
    QCOMPARE(prop.author, std::string("orchestrator"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY2(s.ok(), (s.error.code + " " + s.error.message).c_str());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    const auto& sc = c.snapshot->project.score;
    const auto after = inRange(sc, "STRINGS", 0, sc.timeMap.barToTick(4));
    QCOMPARE(after.size(), cand.notes.size());
    for (std::size_t i = 0; i < after.size(); ++i) {
        QCOMPARE(after[i].start, cand.notes[i].start);
        QCOMPARE(after[i].pitch, cand.notes[i].pitch);
    }
}

void TestOrchOrchestrator::providerCommentary() {
    auto st = makeState(projectFrom(kFixture));
    const auto offline = orch::analyseOrchestration(*st->current());
    QVERIFY(offline.error.empty());
    {
        ai::ScriptedModelProvider mock("scripted-orc", mockCaps(), {okText(R"({"commentary":"Clear foreground over a separated string texture."})")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseOrchestration(*st->current(), {}, ctx);
        QCOMPARE(r.commentary, std::string("Clear foreground over a separated string texture."));
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Mock);
        QVERIFY(r.provenance.label().find("not a real model") != std::string::npos);
        QVERIFY(!orch::promptMinimizationViolation(mock.lastRequest(), ctx.budget).has_value());
        QCOMPARE(r.findings.size(), offline.findings.size());
    }
    {
        ai::ScriptedModelProvider mock("scripted-orc", mockCaps(), {okText("not json")});
        orch::RoleContext ctx;
        ctx.provider = &mock;
        const auto r = orch::analyseOrchestration(*st->current(), {}, ctx);
        QVERIFY(r.commentary.empty());
        QCOMPARE(r.provenance.source, orch::ProvenanceSource::Offline);
    }
    QCOMPARE(orch::orchestrationReviewToJson(offline).dump(), orch::orchestrationReviewToJson(orch::analyseOrchestration(*st->current())).dump());
}

MG_QTEST_GUILESS_MAIN(test_orch_orchestrator, TestOrchOrchestrator)
#include "test_orch_orchestrator.moc"
