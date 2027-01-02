// MG-217 revision specialist: minimal bar-window patches for independent-critic findings (regenerate_phrase with the
// planned engine and a new seed), private dry runs with the MG-202 lock invariant, reduced finding deviation,
// rejection of guarded-objective regressions, Pareto comparison of variants, exact change reports, locked and
// user-protected material untouched, proposals through the MG-202 state. Fixtures are original inline MGL plans
// (PPQ 96, 4/4 = 384 ticks per bar). The oracle in this file re-localizes the finding's metric and recounts unchanged
// notes and objective values independently.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/revision_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "../../src/orchestration/specialists/revision_checks.h"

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
    "MGL 1\nCOMPOSITION \"Revision fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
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
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
orch::CriticReport criticOf(const orch::Snapshot& s) {
    orch::CriticOptions o;
    o.flagThreshold = 0.05;
    return orch::critique(orch::criticInputFrom(s), o);
}
std::string why(const orch::RevisionResult& r) {
    std::string s = r.error.code + " " + r.error.message;
    for (const auto& d : r.skipped) s += "\n  skip " + d.findingId + ": " + d.reason;
    for (const auto& d : r.rejected) s += "\n  reject " + d.findingId + " " + d.candidate + ": " + d.reason;
    return s;
}
using Key = std::tuple<Tick, int, Tick, int>;
// Oracle: notes outside (track, [ws, we)) unchanged.
bool outsideUnchanged(const Composition& a, const Composition& b, const std::string& trk, Tick ws, Tick we) {
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        std::vector<Key> x, y;
        for (const auto& n : a.tracks[i].notes)
            if (a.tracks[i].name != trk || n.start < ws || n.start >= we) x.push_back({n.start, n.pitch, n.duration, n.velocity});
        for (const auto& n : b.tracks[i].notes)
            if (b.tracks[i].name != trk || n.start < ws || n.start >= we) y.push_back({n.start, n.pitch, n.duration, n.velocity});
        std::sort(x.begin(), x.end());
        std::sort(y.begin(), y.end());
        if (x != y) return false;
    }
    return true;
}
std::optional<double> sliceDeviation(const Composition& c, const std::string& metric, int bar0, int bars) {
    analysis::LocalizationOptions lo;
    lo.kinds = {analysis::SliceKind::Bar};
    auto loc = analysis::localizeMetric(c, metric, lo);
    if (!loc) return std::nullopt;
    for (const auto& s : loc->slices)
        if (s.startBar == bar0 && s.endBar == bar0 + bars && !s.unknown) return s.deviation;
    return std::nullopt;
}
std::optional<double> metricValue(const Composition& c, const std::string& id) {
    for (const auto& v : analysis::computeAllMetrics(c))
        if (v.id == id && !v.unknown) return v.value;
    return std::nullopt;
}
}  // namespace

class TestOrchRevision : public QObject {
    Q_OBJECT
private slots:
    void roleProfile();
    void minimalPatches();
    void reportsChanges();
    void rejectsRegressions();
    void lockedUntouched();
    void protectedAndTrackWide();
    void deterministic();
    void badRequests();
    void proposalThroughState();
    void rejectsPlantedVariants();
    void outsideAndDistance();
    void lockedNoteAndSectionAreReallyTried();
    void otherSectionsKeepTheirEngine();
};

void TestOrchRevision::roleProfile() {
    const auto* p = orch::findRoleProfile("revision_specialist");
    QVERIFY(p && p->proposesChanges);
}

void TestOrchRevision::minimalPatches() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto crit = criticOf(*s);
    QVERIFY2(!crit.findings.empty(), crit.summary.c_str());
    const auto res = orch::proposeRevisions(*s, crit);
    QVERIFY2(res.ok() && !res.candidates.empty(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        QCOMPARE(cand.transaction.ops.size(), std::size_t(1));
        QCOMPARE(cand.transaction.ops.front().kind, mgl::TxOpKind::RegeneratePhrase);
        QCOMPARE(cand.transaction.ops.front().track, cand.track);
        mgl::Project copy = s->project;
        auto rec = mgl::applyTransaction(copy, cand.transaction);
        QVERIFY2(rec.ok, describe(rec.diagnostics).c_str());
        const Tick ws = (cand.bar - 1) * 384, we = (cand.bar - 1 + cand.bars) * 384;
        QVERIFY(outsideUnchanged(s->project.score, copy.score, cand.track, ws, we));
        const auto dev = sliceDeviation(copy.score, cand.metric, cand.bar - 1, cand.bars);
        QVERIFY(dev.has_value());
        QVERIFY(std::abs(*dev - cand.deviationAfter) < 1e-3);
        QVERIFY(std::abs(*dev) < std::abs(cand.deviationBefore));
        for (const auto& t : copy.plan.tracks) {  // the plan's engines are unchanged by a regeneration
            const auto* o = [&]() -> const mgl::TrackStmt* {
                for (const auto& x : s->project.plan.tracks)
                    if (x.name == t.name) return &x;
                return nullptr;
            }();
            QVERIFY(o && o->engine == t.engine);
        }
    }
    for (std::size_t i = 1; i < res.candidates.size(); ++i) QVERIFY(res.candidates[i - 1].front <= res.candidates[i].front);
}

void TestOrchRevision::reportsChanges() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto res = orch::proposeRevisions(*s, criticOf(*s));
    QVERIFY2(res.ok(), why(res).c_str());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto d = mgl::diffProjects(s->project, copy);
        QCOMPARE(cand.notesAdded, static_cast<int>(d.notesAdded.size()));
        QCOMPARE(cand.notesRemoved, static_cast<int>(d.notesRemoved.size()));
        QCOMPARE(cand.notesModified, static_cast<int>(d.notesModified.size()));
        QVERIFY(cand.notesAdded + cand.notesRemoved + cand.notesModified > 0);
        QVERIFY(cand.rationale.find(cand.findingId) != std::string::npos);
    }
}

void TestOrchRevision::rejectsRegressions() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto crit = criticOf(*s);
    const auto free = orch::proposeRevisions(*s, crit);
    QVERIFY2(free.ok(), why(free).c_str());
    // find a metric that the first accepted variant changes, then pin it to its current value with zero tolerance
    const auto& cand = free.candidates.front();
    mgl::Project copy = s->project;
    QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
    std::string pinned;
    double v0 = 0;
    for (const char* id : {"pitch.range_semitones", "melody.stepwise_ratio", "rhythm.syncopation", "texture.polyphony_mean", "melody.leap_recovery",
                           "interval.gap_fill", "harmony.chord_tone_ratio", "rhythm.accent_alignment"}) {
        const auto a = metricValue(s->project.score, id), b = metricValue(copy.score, id);
        if (a && b && std::abs(*a - *b) > 0.01) {
            pinned = id;
            v0 = *a;
            break;
        }
    }
    QVERIFY2(!pinned.empty(), "no metric changed");
    orch::RevisionRequest req;
    req.findings = {cand.findingId};
    analysis::Objective o;
    o.metricId = pinned;
    o.sense = analysis::ObjectiveSense::Target;
    o.low = v0;
    o.high = v0;
    req.constraints.objectives = {o};
    req.constraints.maxRegression = 0.0;
    const auto guarded = orch::proposeRevisions(*s, crit, req);
    // the same seed is tried and rejected for the regression; every accepted variant keeps the pinned metric
    bool sawRegression = std::any_of(guarded.rejected.begin(), guarded.rejected.end(), [&](const orch::RevisionRejection& r) {
        return r.candidate == "seed " + std::to_string(cand.seed) && r.reason.find("regresses " + pinned) != std::string::npos;
    });
    QVERIFY2(sawRegression, why(guarded).c_str());
    for (const auto& c : guarded.candidates) {
        mgl::Project g = s->project;
        QVERIFY(mgl::applyTransaction(g, c.transaction).ok);
        QVERIFY(std::abs(*metricValue(g.score, pinned) - v0) < 1e-6);
    }
}

void TestOrchRevision::lockedUntouched() {
    auto st = makeState(projectFrom(kFixture));
    const auto s0 = st->current();
    const auto free = orch::proposeRevisions(*s0, criticOf(*s0));
    QVERIFY2(free.ok(), why(free).c_str());
    const auto& first = free.candidates.front();
    // lock one note inside the first variant's window
    StableId id = 0;
    for (const auto& n : track(s0->project.score, first.track)->notes)
        if (id == 0 && n.start >= (first.bar - 1) * 384 && n.start < (first.bar - 1 + first.bars) * 384) id = n.id;
    QVERIFY(id != 0);
    orch::LockEdit e;
    e.target = orch::LockTarget::Note;
    e.noteId = id;
    approveLock(*st, e);
    const auto s = st->current();
    const Note lockedNote = *std::find_if(track(s->project.score, first.track)->notes.begin(), track(s->project.score, first.track)->notes.end(),
                                          [&](const Note& n) { return n.id == id; });
    const auto res = orch::proposeRevisions(*s, criticOf(*s));
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
        const auto& notes = track(copy.score, first.track)->notes;
        QVERIFY(std::find(notes.begin(), notes.end(), lockedNote) != notes.end());
    }
    if (!res.candidates.empty()) {
        auto staged = st->stage(orch::revisionProposal(*s, res.candidates.front()));
        QVERIFY(staged.ok());
        auto c = st->approve({staged.pending->id, staged.pending->baseRevision, "user"});
        QVERIFY(c.ok());
        const auto& notes = track(c.snapshot->project.score, first.track)->notes;
        QVERIFY(std::find(notes.begin(), notes.end(), lockedNote) != notes.end());
    }
    // a locked track is never revised
    auto st2 = makeState(projectFrom(kFixture));
    orch::LockEdit t;
    t.target = orch::LockTarget::Track;
    t.name = first.track;
    approveLock(*st2, t);
    const auto r2 = orch::proposeRevisions(*st2->current(), criticOf(*st2->current()));
    for (const auto& cand : r2.candidates) QVERIFY(cand.track != first.track);
}

// SC-003, FR-005: the lock is on a note that the free variant changes, so "nothing locked changed" can fail; and a locked
// section is skipped before any variant is tried.
void TestOrchRevision::lockedNoteAndSectionAreReallyTried() {
    auto st = makeState(projectFrom(kFixture));
    const auto s0 = st->current();
    const auto free = orch::proposeRevisions(*s0, criticOf(*s0));
    QVERIFY2(free.ok(), why(free).c_str());
    const auto same = [](const Note& a, const Note& b) { return a.start == b.start && a.pitch == b.pitch && a.duration == b.duration && a.velocity == b.velocity; };
    const orch::RevisionCandidate* changing = nullptr;
    Note note;
    for (const auto& cand : free.candidates) {
        mgl::Project copy = s0->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        const auto& after = track(copy.score, cand.track)->notes;
        for (const auto& n : track(s0->project.score, cand.track)->notes)
            if (!changing && std::none_of(after.begin(), after.end(), [&](const Note& x) { return same(x, n); })) {
                changing = &cand;
                note = n;
            }
    }
    QVERIFY2(changing, "no free variant removes or changes a note");
    orch::LockEdit e;
    e.target = orch::LockTarget::Note;
    e.noteId = note.id;
    approveLock(*st, e);
    const auto s = st->current();
    mgl::Project copy = s->project;
    mgl::Transaction again = changing->transaction;  // the very change that took the note away
    again.baseRevision = s->contentRevision;
    if (mgl::applyTransaction(copy, again).ok) QVERIFY(orch::lockViolations(s->project.score, copy.score).empty());
    const auto& kept = track(copy.score, changing->track)->notes;
    QVERIFY(std::any_of(kept.begin(), kept.end(), [&](const Note& x) { return x.id == note.id && same(x, note); }));

    auto st2 = makeState(projectFrom(kFixture));
    const int sectionBars = 4;  // sections A and B of the fixture
    const std::string label = (changing->bar - 1) / sectionBars == 0 ? "A" : "B";
    orch::LockEdit l;
    l.target = orch::LockTarget::Section;
    l.name = label;
    approveLock(*st2, l);
    const auto crit = criticOf(*st2->current());
    orch::RevisionRequest all;
    all.maxFindings = 16;
    const auto res = orch::proposeRevisions(*st2->current(), crit, all);
    int skippedThere = 0;
    for (const auto& f : crit.findings) {
        if (f.kind == "track" || ((f.bar - 1) / sectionBars == 0 ? "A" : "B") != label) continue;
        for (const auto& r : res.rejected) QVERIFY2(r.findingId != f.id, r.reason.c_str());
        for (const auto& c : res.candidates) QVERIFY(c.findingId != f.id);
        for (const auto& r : res.skipped)
            if (r.findingId == f.id && r.reason.find("locked") != std::string::npos) ++skippedThere;
    }
    QVERIFY2(skippedThere > 0, why(res).c_str());
}

void TestOrchRevision::protectedAndTrackWide() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto crit = criticOf(*s);
    orch::RevisionRequest req;
    req.maxFindings = 16;
    req.constraints.protectTracks = {"LEAD", "BASS"};
    const auto res = orch::proposeRevisions(*s, crit, req);
    QCOMPARE(res.error.code, std::string("orch.revision.infeasible"));
    QVERIFY(res.candidates.empty());
    QVERIFY(std::any_of(res.skipped.begin(), res.skipped.end(), [](const orch::RevisionRejection& r) { return r.reason.find("protected") != std::string::npos; }));
    for (const auto& f : crit.findings)
        if (f.kind == "track") {
            orch::RevisionRequest one;
            one.findings = {f.id};
            const auto r = orch::proposeRevisions(*s, crit, one);
            QVERIFY(!r.skipped.empty() && r.skipped.front().reason.find("track-wide") != std::string::npos);
            break;
        }
}

void TestOrchRevision::deterministic() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto crit = criticOf(*s);
    const auto a = orch::proposeRevisions(*s, crit), b = orch::proposeRevisions(*s, crit);
    QCOMPARE(a.candidates.size(), b.candidates.size());
    for (std::size_t i = 0; i < a.candidates.size(); ++i) {
        QCOMPARE(a.candidates[i].id, b.candidates[i].id);
        QCOMPARE(mgl::transactionToJson(a.candidates[i].transaction).dump(), mgl::transactionToJson(b.candidates[i].transaction).dump());
    }
    QVERIFY(a.candidates.size() <= 4 * 2);
}

void TestOrchRevision::badRequests() {
    auto st = makeState(projectFrom(kFixture));
    const auto s = st->current();
    const auto crit = criticOf(*s);
    auto code = [&](orch::RevisionRequest r) { return orch::proposeRevisions(*s, crit, r).error.code; };
    orch::RevisionRequest r;
    r.maxFindings = 0;
    QCOMPARE(code(r), std::string("orch.revision.bad_request"));
    r = {};
    r.candidatesPerFinding = 9;
    QCOMPARE(code(r), std::string("orch.revision.bad_request"));
    r = {};
    r.findings = {"no-such-finding"};
    QCOMPARE(code(r), std::string("orch.revision.bad_request"));
    r = {};
    r.constraints.maxRegression = -0.1;
    QCOMPARE(code(r), std::string("orch.revision.bad_request"));
    r = {};
    analysis::Objective o;
    o.metricId = "no.such_metric";
    r.constraints.objectives = {o};
    QCOMPARE(code(r), std::string("orch.revision.bad_request"));
    orch::CriticReport empty = crit;
    empty.findings.clear();
    QCOMPARE(orch::proposeRevisions(*s, empty).error.code, std::string("orch.revision.no_findings"));
    orch::CriticReport failed;
    failed.error = "orch.critic.bad_options";
    QCOMPARE(orch::proposeRevisions(*s, failed).error.code, std::string("orch.revision.bad_request"));
}

void TestOrchRevision::proposalThroughState() {
    auto st = makeState(projectFrom(kFixture));
    const auto before = st->current();
    const auto res = orch::proposeRevisions(*before, criticOf(*before));
    QVERIFY2(res.ok(), why(res).c_str());
    const auto prop = orch::revisionProposal(*before, res.candidates.front());
    QCOMPARE(prop.author, std::string("revision_specialist"));
    QVERIFY(!prop.rationale.empty());
    auto s = st->stage(prop);
    QVERIFY(s.ok());
    QCOMPARE(st->current().get(), before.get());
    auto c = st->approve({s.pending->id, s.pending->baseRevision, "user"});
    QVERIFY(c.ok());
    mgl::Project copy = before->project;
    QVERIFY(mgl::applyTransaction(copy, res.candidates.front().transaction).ok);
    QCOMPARE(mgl::revisionOf(copy), c.snapshot->contentRevision);
}

// MG-3076: variants that must be thrown away, planted through the role. The bass engine bass_root_fifth does not use the
// seed, so every attempt writes the same notes into the window.
void TestOrchRevision::rejectsPlantedVariants() {
    constexpr int kAttempts = 8;  // 4 x the default of two variants per finding
    mgl::Project song = projectFrom(kFixture);
    const auto crit = criticOf(*makeState(song)->current());
    const auto found = std::find_if(crit.findings.begin(), crit.findings.end(), [](const orch::CriticFinding& f) { return f.kind == "bar"; });
    QVERIFY2(found != crit.findings.end(), crit.summary.c_str());
    const Tick ws = (found->bar - 1) * 384, we = (found->bar - 1 + found->bars) * 384;

    // write the window once, so that the song holds exactly what the engine writes there
    mgl::Transaction regenerate;
    regenerate.baseRevision = mgl::revisionOf(song);  // a patch names the version it was prepared against
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::RegeneratePhrase;
    op.track = "BASS";
    op.from = found->bar;
    op.to = found->bar + found->bars - 1;
    op.seed = 1;
    regenerate.ops.push_back(op);
    const auto applied = mgl::applyTransaction(song, regenerate);
    QVERIFY2(applied.ok, describe(applied.diagnostics).c_str());

    // the same finding, now about the bass notes of the window; without metrics no objective is guarded
    auto plantOn = [&](const orch::Snapshot& s, double deviation) {
        orch::CriticReport report = crit;
        report.metrics.clear();
        report.findings = {*found};
        auto& f = report.findings.front();
        f.locked = false;
        f.deviation = deviation;
        f.noteIds.clear();
        for (const auto& n : track(s.project.score, "BASS")->notes)
            if (n.start >= ws && n.start < we) f.noteIds.push_back(n.id);
        return report;
    };
    auto countReason = [](const orch::RevisionResult& r, const std::string& text) {
        return static_cast<int>(std::count_if(r.rejected.begin(), r.rejected.end(),
                                              [&](const orch::RevisionRejection& x) { return x.reason.find(text) != std::string::npos; }));
    };

    // (1) every variant equals the current notes
    const auto same = makeState(song);
    const auto unchanged = orch::proposeRevisions(*same->current(), plantOn(*same->current(), 1000));
    QVERIFY2(unchanged.candidates.empty() && unchanged.skipped.empty(), why(unchanged).c_str());
    QCOMPARE(static_cast<int>(unchanged.rejected.size()), kAttempts);
    QCOMPARE(countReason(unchanged, "the window is (almost) unchanged"), kAttempts);
    for (int i = 0; i < kAttempts; ++i)  // the first finding is tried with the plan's seed and the seven after it
        QCOMPARE(unchanged.rejected[static_cast<std::size_t>(i)].candidate, "seed " + std::to_string(1 + static_cast<std::uint64_t>(i)));

    // (2) the bass notes of the window were changed by hand: the first variant differs from them, the others equal it
    mgl::Project edited = song;
    for (auto& t : edited.score.tracks)
        if (t.name == "BASS")
            for (auto& n : t.notes)
                if (n.start >= ws && n.start < we) n.pitch += 1;
    const auto hand = makeState(edited);
    const auto twice = orch::proposeRevisions(*hand->current(), plantOn(*hand->current(), 1000));
    QVERIFY2(twice.ok() && twice.candidates.size() == 1 && twice.skipped.empty(), why(twice).c_str());
    QCOMPARE(static_cast<int>(twice.rejected.size()), kAttempts - 1);
    QCOMPARE(countReason(twice, "too close to an accepted variant"), kAttempts - 1);

    // (3) the same song, but the problem is already as small as it can be
    const auto noGain = orch::proposeRevisions(*hand->current(), plantOn(*hand->current(), 0));
    QVERIFY2(noGain.candidates.empty() && noGain.skipped.empty(), why(noGain).c_str());
    QCOMPARE(static_cast<int>(noGain.rejected.size()), kAttempts);
    QCOMPARE(countReason(noGain, "does not reduce the deviation of " + found->metric), kAttempts);
}

// MG-3076: no engine can write outside the window, so the check for the rest of the song gets planted songs directly; and
// the distance between two windows at and around the limit of 0.1.
void TestOrchRevision::outsideAndDistance() {
    const Composition song = projectFrom(kFixture).score;
    const Tick ws = 384, we = 768;  // bar 2
    auto unchanged = [&](const Composition& c) { return orch::detail::outsideUnchanged(song, c, "BASS", ws, we); };
    auto bass = [](Composition& c) -> std::vector<Note>& {
        for (auto& t : c.tracks)
            if (t.name == "BASS") return t.notes;
        qFatal("the fixture has no BASS track");
        return c.tracks.front().notes;
    };
    auto noteIn = [](std::vector<Note>& notes, Tick from, Tick to) -> Note& {
        const auto it = std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return n.start >= from && n.start < to; });
        if (it == notes.end()) qFatal("the fixture has no note in the asked bars");
        return *it;
    };

    QVERIFY(unchanged(song));
    Composition inside = song;
    noteIn(bass(inside), ws, we).pitch += 1;
    QVERIFY(unchanged(inside));

    Composition before = song;  // a note that starts before the window, even when it sounds into it
    noteIn(bass(before), 0, ws).duration = we;
    QVERIFY(!unchanged(before));
    Composition after = song;  // the window ends before its last tick
    noteIn(bass(after), we, we + 384).pitch += 1;
    QVERIFY(!unchanged(after));
    Composition otherTrack = song;
    for (auto& t : otherTrack.tracks)
        if (t.name == "LEAD") noteIn(t.notes, ws, we).velocity = noteIn(t.notes, ws, we).velocity == 1 ? 2 : 1;
    QVERIFY(!unchanged(otherTrack));
    Composition articulation = song;
    noteIn(bass(articulation), 0, ws).articulation = Articulation::Marcato;
    QVERIFY(!unchanged(articulation));
    Composition oneTrackLess = song;
    oneTrackLess.tracks.pop_back();
    QVERIFY(!unchanged(oneTrackLess));
    Composition oneTrackMore = song;
    oneTrackMore.tracks.push_back(oneTrackMore.tracks.back());
    QVERIFY(!unchanged(oneTrackMore));

    auto line = [](int count) {
        std::vector<Note> notes;
        for (int i = 0; i < count; ++i) {
            Note n;
            n.start = i * 48;
            n.duration = 48;
            n.pitch = 48 + i;
            notes.push_back(n);
        }
        return notes;
    };
    QCOMPARE(orch::detail::jaccardDistance({}, {}), 0.0);
    QCOMPARE(orch::detail::jaccardDistance(line(10), line(10)), 0.0);
    QCOMPARE(orch::detail::jaccardDistance(line(10), {}), 1.0);
    auto shorter = line(10);  // length and loudness do not count
    shorter.front().duration = 12;
    shorter.front().velocity = 1;
    QCOMPARE(orch::detail::jaccardDistance(line(10), shorter), 0.0);
    const auto tooClose = [](const std::vector<Note>& a, const std::vector<Note>& b) { return orch::detail::tooClose(a, b, orch::kMinRevisionDistance); };
    QVERIFY(!tooClose(line(8), line(9)));   // 1/9
    QVERIFY(!tooClose(line(9), line(10)));  // 1/10, the limit itself, although the computed value is a hair less than 0.1
    QVERIFY(tooClose(line(10), line(11)));  // 1/11
    QVERIFY(tooClose(line(19), line(20)));  // 1/20
}

// MG-2033: two sections with other engines. Bars of section A are regenerated; every bar of the song keeps the engine that the
// first plan names for it, read from the song's own record. Planted: one engine for the whole track.
void TestOrchRevision::otherSectionsKeepTheirEngine() {
    const auto project = projectFrom("MGL 1\nCOMPOSITION \"Two engines\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
                                     "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6; IN B { ENGINE contour_wave } }\n"
                                     "TRACK BASS { ENGINE bass_root_fifth; ROLE bass; IN B { ENGINE bass_walking } }\n");
    // The engine of each of the eight bars; empty where none or more than one is named.
    const auto byBar = [](const std::vector<mg::EngineBars>& spans) {
        std::vector<std::string> out(8);
        for (const auto& s : spans)
            for (int bar = s.from; bar <= s.to && bar <= 8; ++bar) out[static_cast<std::size_t>(bar - 1)] = s.engine;
        return out;
    };
    const auto keepsPlan = [&](const mgl::Project& after) {
        for (const auto& t : after.score.tracks) {
            const auto now = mgl::engineBars(after.plan, after.score, t);
            if (!now || byBar(*now) != byBar(mgl::plannedEngineBars(project.plan, t.name))) return false;
        }
        return after.score.tracks.size() == 2;
    };
    const auto bass = byBar(mgl::plannedEngineBars(project.plan, "BASS"));
    QCOMPARE(bass[0], std::string("bass_root_fifth"));
    QCOMPARE(bass[7], std::string("bass_walking"));
    QVERIFY(keepsPlan(project));

    for (const char* name : {"LEAD", "BASS"}) {
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::RegeneratePhrase;
        op.track = name;
        op.from = 2;
        op.to = 3;
        op.seed = 99;
        mgl::Transaction tx;
        tx.baseRevision = mgl::revisionOf(project);
        tx.ops = {op};
        mgl::Project copy = project;
        const auto done = mgl::applyTransaction(copy, tx);
        QVERIFY2(done.ok, describe(done.diagnostics).c_str());
        QVERIFY(keepsPlan(copy));
    }
    // The same for what the revision role proposes.
    auto st = makeState(project);
    const auto s = st->current();
    const auto res = orch::proposeRevisions(*s, criticOf(*s));
    QVERIFY2(res.ok(), why(res).c_str());
    QVERIFY(!res.candidates.empty());
    for (const auto& cand : res.candidates) {
        mgl::Project copy = s->project;
        QVERIFY(mgl::applyTransaction(copy, cand.transaction).ok);
        QVERIFY2(keepsPlan(copy), cand.id.c_str());
    }

    mgl::Project songWide = project;
    for (const auto& t : std::vector<Track>(songWide.score.tracks))
        if (t.name == "BASS") mgl::setEngineBars(songWide.plan, songWide.score, t, {{"bass_root_fifth", 1, 8}});
    QVERIFY(!keepsPlan(songWide));
}

MG_QTEST_GUILESS_MAIN(test_orch_revision, TestOrchRevision)
#include "test_orch_revision.moc"
