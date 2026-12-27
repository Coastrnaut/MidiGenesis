// MG-202 composition state: immutable shared snapshots, stale refusal, approvals, locks, history and revert.
// Fixture: tests/fixtures/orchestration/state_project.mgl (original material, PPQ 96, 4 bars of 4/4). Expectations are
// derived by hand from the fixture or from the public MGL API (resolveMotifs, revisionOf) as an independent oracle.
#include "mg_test_main.h"
#include <QtTest>

#include <QFile>

#include <algorithm>
#include <atomic>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
std::string describe(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += mgl::formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
mgl::Document planDoc() {
    auto r = mgl::parseText(readFile(QStringLiteral(MG_FIXTURE_DIR) + "/orchestration/state_project.mgl"));
    if (!r.ok()) qFatal("fixture: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
mgl::Project project() {
    mgl::Project p;
    p.plan = planDoc();
    mgl::CompileOptions o;
    o.seed = 7;
    auto c = mgl::compile(p.plan, o);
    if (!c.ok()) qFatal("compile: %s", describe(c.diagnostics).c_str());
    p.score = *c.composition;
    return p;
}
orch::IntentConstraint constraint(std::string id, orch::ConstraintKind k, std::string value, bool hard = true, std::string owner = "user") {
    orch::IntentConstraint c;
    c.id = std::move(id);
    c.kind = k;
    c.value = std::move(value);
    c.hard = hard;
    c.owner = std::move(owner);
    return c;
}
std::unique_ptr<orch::CompositionState> makeState(orch::StateLimits limits = {}) {
    auto r = orch::CompositionState::create(project(), {constraint("tempo_target", orch::ConstraintKind::Tempo, "96 bpm"),
                                                        constraint("mood", orch::ConstraintKind::Mood, "calm", false)},
                                            limits);
    if (!r.ok()) qFatal("create: %s %s", r.error.code.c_str(), r.error.message.c_str());
    return std::move(r.state);
}
std::string dump(const orch::Snapshot& s) { return orch::snapshotToJson(s).dump(); }
std::string dumpState(const orch::CompositionState& st) {
    std::string out = dump(*st.current());
    for (const auto& h : st.history()) out += "|" + std::to_string(h.sequence) + ":" + h.contentRevision + ":" + h.summary;
    return out;
}
mgl::TxOp program(const std::string& track, int prog) {
    mgl::TxOp o;
    o.kind = mgl::TxOpKind::AdjustTrack;
    o.track = track;
    o.program = prog;
    return o;
}
orch::ChangeRequest txRequest(const orch::Snapshot& s, std::vector<mgl::TxOp> ops, std::string author = "user") {
    auto r = orch::requestOn(s, std::move(author), orch::ChangeKind::Transaction);
    r.transaction.ops = std::move(ops);
    r.rationale = "test change";
    return r;
}
orch::Approval approvalFor(const orch::PendingInfo& p, std::string approver = "user") { return {p.id, p.baseRevision, std::move(approver)}; }
// Stages and approves; fails the test on refusal.
orch::SnapshotPtr commit(orch::CompositionState& st, const orch::ChangeRequest& r) {
    auto s = st.stage(r);
    if (!s.ok()) {
        QTest::qFail(("stage refused: " + s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str(), __FILE__, __LINE__);
        return nullptr;
    }
    auto c = st.approve(approvalFor(*s.pending));
    if (!c.ok()) {
        QTest::qFail(("approve refused: " + c.error.code + " " + c.error.message).c_str(), __FILE__, __LINE__);
        return nullptr;
    }
    return c.snapshot;
}
// Stages and expects a refusal with `code`, leaving the state byte-identical.
void expectStageRefused(orch::CompositionState& st, const orch::ChangeRequest& r, const std::string& code) {
    const std::string before = dumpState(st);
    const auto pendingBefore = st.pending().size();
    auto s = st.stage(r);
    if (s.ok()) { QTest::qFail(("expected refusal " + code + "; staged: " + s.pending->preview.summary).c_str(), __FILE__, __LINE__); return; }
    if (s.error.code != code)
        QTest::qFail(("expected " + code + " got " + s.error.code + " " + s.error.message + "\n" + describe(s.error.diagnostics)).c_str(), __FILE__, __LINE__);
    if (dumpState(st) != before) QTest::qFail("state changed after refused staging", __FILE__, __LINE__);
    if (st.pending().size() != pendingBefore) QTest::qFail("refused staging created a pending change", __FILE__, __LINE__);
}
orch::ChangeRequest lockRequest(const orch::Snapshot& s, orch::LockEdit e, std::string author = "user") {
    auto r = orch::requestOn(s, std::move(author), orch::ChangeKind::LockUpdate);
    r.lockEdits.push_back(std::move(e));
    return r;
}
orch::LockEdit lockTrack(const std::string& name, bool locked = true) {
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = name;
    e.locked = locked;
    return e;
}
const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
}  // namespace

class TestOrchState : public QObject {
    Q_OBJECT
private slots:
    void snapshotContents();
    void concurrentReadersSeeSameSnapshot();
    void oldSnapshotUnchangedAfterCommit();
    void staleApprovalRefused();
    void staleStagingRefused();
    void nothingChangesWithoutApproval();
    void approvalMustMatch();
    void checkingAnApproval();
    void lockedMaterialRefused();
    void lockInvariantOracle();
    void takesOverTheLocksOfASong();
    void authorRules();
    void constraintValidation();
    void emptyChangeRefused();
    void planRevisionCompilesOverBase();
    void approvedEqualsPreview();
    void historyAppendOnly();
    void revertRestoresExactly();
    void revertEvictedRefused();
    void boundsRefused();
    void summaryJsonDeterministic();
};

void TestOrchState::snapshotContents() {
    auto st = makeState();
    auto s = st->current();
    QVERIFY(s);
    QCOMPARE(s->sequence, std::uint64_t(1));
    QCOMPARE(s->parent, std::uint64_t(0));
    QCOMPARE(s->contentRevision, mgl::revisionOf(s->project));
    // motif library: independent oracle = resolveMotifs over the same plan
    const auto res = mgl::resolveMotifs(s->project.plan);
    QVERIFY(res.ok());
    QCOMPARE(s->motifs.size(), std::size_t(2));
    QCOMPARE(s->motifs[0].name, std::string("HOOK"));
    QVERIFY(!s->motifs[0].phrase);
    QCOMPARE(s->motifs[0].identity, res.motifs.at("HOOK").identity);
    QCOMPARE(s->motifs[0].notes.size(), std::size_t(4));
    QCOMPARE(*s->motifs[0].notes[0].pitch, 67);  // G4
    QCOMPARE(s->motifs[1].name, std::string("ANSWER"));
    QVERIFY(s->motifs[1].phrase);
    QCOMPARE(s->motifs[1].identity, res.phrases.at("ANSWER").identity);
    QCOMPARE(s->motifs[1].notes.size(), std::size_t(8));
    // timeline (hand-derived from the fixture)
    QCOMPARE(s->timeline.totalBars, 4);
    QCOMPARE(s->timeline.totalBars, s->project.score.totalBars());
    QCOMPARE(s->timeline.ppq, 96);
    QCOMPARE(s->timeline.key, std::string("G major"));
    QCOMPARE(s->timeline.sections.size(), std::size_t(2));
    QCOMPARE(s->timeline.sections[0].label, std::string("VERSE"));
    QCOMPARE(s->timeline.sections[0].startBar, 0);
    QCOMPARE(s->timeline.sections[0].bars, 2);
    QCOMPARE(s->timeline.sections[1].label, std::string("CHORUS"));
    QCOMPARE(s->timeline.sections[1].startBar, 2);
    QCOMPARE(s->timeline.tempos, std::vector<double>{96.0});
    QCOMPARE(s->timeline.meters, std::vector<std::string>{"4/4@0"});
    // constraints sorted by id; no locks yet
    QCOMPARE(s->constraints.size(), std::size_t(2));
    QCOMPARE(s->constraints[0].id, std::string("mood"));
    QCOMPARE(s->constraints[1].id, std::string("tempo_target"));
    QVERIFY(s->locks.tracks.empty() && s->locks.notes.empty() && s->locks.chords.empty() && s->locks.sections.empty());
    // after a lock update the lock summary reflects it
    auto s2 = commit(*st, lockRequest(*s, lockTrack("BASS")));
    QVERIFY(s2);
    QCOMPARE(s2->locks.tracks, std::vector<std::string>{"BASS"});
    QVERIFY(track(s2->project.score, "BASS")->locked);
}

void TestOrchState::concurrentReadersSeeSameSnapshot() {
    auto st = makeState();
    constexpr int kReaders = 8;
    constexpr int kCommits = 50;
    std::atomic<bool> done{false};
    std::atomic<int> failures{0};
    struct Seen { orch::SnapshotPtr snap; std::string text; };
    std::vector<std::vector<Seen>> seen(kReaders);
    std::vector<std::thread> readers;
    for (int r = 0; r < kReaders; ++r) {
        readers.emplace_back([&, r] {
            std::uint64_t last = 0;
            while (!done.load()) {
                auto s = st->current();
                if (!s) { ++failures; break; }
                if (s->sequence < last) ++failures;  // never goes back
                if (s->sequence != last) {
                    seen[r].push_back({s, dump(*s)});
                    last = s->sequence;
                }
                std::this_thread::yield();
            }
            auto s = st->current();
            seen[r].push_back({s, dump(*s)});
        });
    }
    std::thread writer([&] {
        for (int i = 0; i < kCommits; ++i) {
            auto cur = st->current();
            auto req = txRequest(*cur, {program("BASS", 1 + (i % 2))}, "user");  // alternates 1/2: always a difference
            auto stg = st->stage(req);
            if (!stg.ok()) { ++failures; continue; }
            if (!st->approve(approvalFor(*stg.pending)).ok()) ++failures;
        }
        done.store(true);
    });
    writer.join();
    for (auto& t : readers) t.join();
    QCOMPARE(failures.load(), 0);
    QCOMPARE(st->current()->sequence, std::uint64_t(1 + kCommits));
    // every snapshot a reader held is unchanged, and readers on the same sequence hold identical content
    std::map<std::uint64_t, std::string> bySeq;
    int mismatches = 0;
    std::size_t observations = 0;
    for (const auto& list : seen)
        for (const auto& v : list) {
            ++observations;
            if (dump(*v.snap) != v.text) ++mismatches;
            auto [it, inserted] = bySeq.emplace(v.snap->sequence, v.text);
            if (!inserted && it->second != v.text) ++mismatches;
        }
    QCOMPARE(mismatches, 0);
    QVERIFY(observations >= std::size_t(kReaders));
    QVERIFY(bySeq.count(1 + kCommits) == 1);  // all readers end on the final snapshot
    QCOMPARE(bySeq[1 + kCommits], dump(*st->current()));
}

void TestOrchState::oldSnapshotUnchangedAfterCommit() {
    auto st = makeState();
    auto s1 = st->current();
    const std::string before = dump(*s1);
    auto s2 = commit(*st, txRequest(*s1, {program("BASS", 40)}));
    QVERIFY(s2);
    QCOMPARE(dump(*s1), before);
    QCOMPARE(s2->sequence, std::uint64_t(2));
    QCOMPARE(s2->parent, std::uint64_t(1));
    QVERIFY(s2->contentRevision != s1->contentRevision);
    QCOMPARE(track(s2->project.score, "BASS")->program, 40);
    QVERIFY(track(s1->project.score, "BASS")->program != 40);
    QCOMPARE(st->current().get(), s2.get());
}

void TestOrchState::staleApprovalRefused() {
    auto st = makeState();
    auto s1 = st->current();
    auto a = st->stage(txRequest(*s1, {program("BASS", 40)}, "melody_specialist"));
    auto b = st->stage(txRequest(*s1, {program("BASS", 41)}, "lead_composer"));
    QVERIFY(a.ok() && b.ok());
    QVERIFY(a.pending->id != b.pending->id);
    QVERIFY(st->approve(approvalFor(*a.pending)).ok());
    const std::string before = dumpState(*st);
    auto r = st->approve(approvalFor(*b.pending));
    QVERIFY(!r.ok());
    QCOMPARE(r.error.code, std::string("orch.state.stale"));
    QCOMPARE(dumpState(*st), before);
    QCOMPARE(track(st->current()->project.score, "BASS")->program, 40);  // first change kept, not overwritten
    QCOMPARE(st->history().size(), std::size_t(2));
    for (const auto& p : st->pending()) {
        if (p.id == b.pending->id) QCOMPARE(p.status, orch::PendingStatus::Stale);
        if (p.id == a.pending->id) QCOMPARE(p.status, orch::PendingStatus::Applied);
    }
    // a stale change can never be approved later
    auto again = st->approve(approvalFor(*b.pending));
    QCOMPARE(again.error.code, std::string("orch.state.not_pending"));
}

void TestOrchState::staleStagingRefused() {
    auto st = makeState();
    auto s1 = st->current();
    QVERIFY(commit(*st, txRequest(*s1, {program("BASS", 40)})));
    expectStageRefused(*st, txRequest(*s1, {program("BASS", 50)}), "orch.state.stale");  // old sequence
    auto r = txRequest(*st->current(), {program("BASS", 50)});
    r.baseRevision = s1->contentRevision;  // current sequence, wrong revision
    expectStageRefused(*st, r, "orch.state.stale");
}

void TestOrchState::nothingChangesWithoutApproval() {
    auto st = makeState();
    const std::string before = dumpState(*st);
    auto a = st->stage(txRequest(*st->current(), {program("BASS", 40)}));
    QVERIFY(a.ok());
    QCOMPARE(a.pending->status, orch::PendingStatus::Pending);
    QVERIFY(!a.pending->preview.diff.empty());
    QCOMPARE(dumpState(*st), before);
    QVERIFY(st->reject(a.pending->id).ok());
    QCOMPARE(dumpState(*st), before);
    QCOMPARE(st->pending()[0].status, orch::PendingStatus::Rejected);
    QCOMPARE(st->approve(approvalFor(*a.pending)).error.code, std::string("orch.state.not_pending"));
    QCOMPARE(st->reject(a.pending->id).code, std::string("orch.state.not_pending"));
    QCOMPARE(st->reject("p999").code, std::string("orch.state.unknown_pending"));
}

void TestOrchState::approvalMustMatch() {
    auto st = makeState();
    auto a = st->stage(txRequest(*st->current(), {program("BASS", 40)}));
    QVERIFY(a.ok());
    const std::string before = dumpState(*st);
    QCOMPARE(st->approve({a.pending->id, a.pending->baseRevision, ""}).error.code, std::string("orch.state.bad_approval"));
    QCOMPARE(st->approve({a.pending->id, "r1-0000", "user"}).error.code, std::string("orch.state.bad_approval"));
    QCOMPARE(st->approve({"p77", a.pending->baseRevision, "user"}).error.code, std::string("orch.state.unknown_pending"));
    QCOMPARE(dumpState(*st), before);
    QCOMPARE(st->pending()[0].status, orch::PendingStatus::Pending);
    auto ok = st->approve(approvalFor(*a.pending));
    QVERIFY(ok.ok());
    QCOMPARE(st->approve(approvalFor(*a.pending)).error.code, std::string("orch.state.not_pending"));  // double approval
    QCOMPARE(st->history().back().approver, std::string("user"));
    QCOMPARE(st->history().back().pendingId, a.pending->id);
}

// MG-3932: the question gives the answer of approve() and changes nothing.
void TestOrchState::checkingAnApproval() {
    orch::StateLimits limits;
    limits.maxHistory = 2;
    auto st = makeState(limits);
    auto a = st->stage(txRequest(*st->current(), {program("BASS", 40)})), b = st->stage(txRequest(*st->current(), {program("BASS", 41)}));
    QVERIFY(a.ok() && b.ok());
    const auto same = [&](const orch::Approval& asked, const std::string& code) {
        const std::string before = dumpState(*st);
        std::vector<orch::PendingStatus> waiting, after;
        for (const auto& p : st->pending()) waiting.push_back(p.status);
        const auto no = st->checkApproval(asked);
        for (const auto& p : st->pending()) after.push_back(p.status);
        const bool untouched = dumpState(*st) == before && waiting == after;
        const auto refused = st->approve(asked).error;
        return untouched && no.code == code && refused.code == code && refused.message == no.message;
    };
    QVERIFY(same({"p77", a.pending->baseRevision, "user"}, "orch.state.unknown_pending"));
    QVERIFY(same({a.pending->id, a.pending->baseRevision, ""}, "orch.state.bad_approval"));
    QVERIFY(st->checkApproval(approvalFor(*a.pending)).ok());
    QCOMPARE(st->pending()[0].status, orch::PendingStatus::Pending);
    QVERIFY(st->approve(approvalFor(*a.pending)).ok());
    QVERIFY(same(approvalFor(*a.pending), "orch.state.not_pending"));
    QVERIFY(same(approvalFor(*b.pending), "orch.state.stale"));
    QCOMPARE(st->pending()[1].status, orch::PendingStatus::Stale);  // marked by approve(), not by the question
    auto c = st->stage(txRequest(*st->current(), {program("BASS", 42)}));
    QVERIFY(c.ok());
    QVERIFY(same(approvalFor(*c.pending), "orch.state.limit"));
}

void TestOrchState::lockedMaterialRefused() {
    auto st = makeState();
    // chord lock (user), then a transaction revising that chord is refused
    orch::LockEdit chord;
    chord.target = orch::LockTarget::Chord;
    chord.chordIndex = 1;
    QVERIFY(commit(*st, lockRequest(*st->current(), chord)));
    QVERIFY(st->current()->project.score.chords[1].locked);
    mgl::TxOp rc;
    rc.kind = mgl::TxOpKind::ReviseChord;
    rc.harmony = "main";
    rc.bar = 2;
    rc.chords = {"Am"};
    expectStageRefused(*st, txRequest(*st->current(), {rc}, "music_theorist"), "orch.state.mgl");
    // track lock: transaction and plan revision dropping the track are refused
    QVERIFY(commit(*st, lockRequest(*st->current(), lockTrack("BASS"))));
    expectStageRefused(*st, txRequest(*st->current(), {program("BASS", 33)}, "lead_composer"), "orch.state.mgl");
    {
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::PlanRevision);
        mgl::Document d = st->current()->project.plan;
        std::erase_if(d.tracks, [](const mgl::TrackStmt& t) { return t.name == "BASS"; });
        r.plan = d;
        expectStageRefused(*st, r, "orch.state.mgl");
    }
    // note lock, then a revert to a revision where that note was unlocked is refused by the lock invariant
    const Track* mel = track(st->current()->project.score, "MEL");
    QVERIFY(mel && !mel->notes.empty());
    orch::LockEdit note;
    note.target = orch::LockTarget::Note;
    note.noteId = mel->notes[0].id;
    QVERIFY(commit(*st, lockRequest(*st->current(), note)));
    QCOMPARE(st->current()->locks.notes, std::vector<StableId>{mel->notes[0].id});
    auto rv = orch::requestOn(*st->current(), "user", orch::ChangeKind::Revert);
    rv.revertTo = 1;
    expectStageRefused(*st, rv, "orch.state.lock_violation");
    // section lock: a plan revision changing the section's length is refused
    orch::LockEdit sec;
    sec.target = orch::LockTarget::Section;
    sec.name = "VERSE";
    QVERIFY(commit(*st, lockRequest(*st->current(), sec)));
    {
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::PlanRevision);
        mgl::Document d = st->current()->project.plan;
        d.sections[0].bars = 3;
        r.plan = d;
        auto s = st->stage(r);
        QVERIFY(!s.ok());
        QVERIFY(s.error.code == "orch.state.mgl" || s.error.code == "orch.state.lock_violation");
    }
    // MG-3561: the place of a section names it too; a place without one is an unknown target
    orch::LockEdit place = sec;
    place.name = "VERSE, bar 1";
    place.locked = false;
    QVERIFY(commit(*st, lockRequest(*st->current(), place)));
    QVERIFY(st->current()->locks.sections.empty());
    place.name = "VERSE, bar 2";
    expectStageRefused(*st, lockRequest(*st->current(), place), "orch.state.invalid_request");
    // unknown lock targets are invalid requests
    orch::LockEdit bad = lockTrack("NOPE");
    expectStageRefused(*st, lockRequest(*st->current(), bad), "orch.state.invalid_request");
}

// MG-4044: exactly the locks of the song, as one version of the person's; nothing else changes, and equal locks are no version.
void TestOrchState::takesOverTheLocksOfASong() {
    auto st = makeState();
    const auto first = st->current();
    Composition song = first->project.score;
    QCOMPARE(QString::fromStdString(st->takeLocks(song).error.code), QString("orch.state.empty_change"));
    QCOMPARE(st->history().size(), std::size_t(1));

    const auto waiting = st->stage(txRequest(*first, {program(song.tracks[0].name, 33)}));
    QVERIFY(waiting.ok());
    song.tracks[0].locked = true;
    song.title = "Another title";  // only the locks are taken
    const auto taken = st->takeLocks(song);
    QVERIFY2(taken.ok(), taken.error.message.c_str());
    QCOMPARE(taken.snapshot->sequence, std::uint64_t(2));
    QVERIFY(st->current() == taken.snapshot);
    QCOMPARE(taken.snapshot->locks.tracks, std::vector<std::string>{song.tracks[0].name});
    QCOMPARE(taken.snapshot->constraints.size(), first->constraints.size());
    Composition expected = first->project.score;
    expected.tracks[0].locked = true;
    QCOMPARE(toJson(taken.snapshot->project.score).dump(), toJson(expected).dump());
    QCOMPARE(st->history().back().kind, std::string("lock_update"));
    QCOMPARE(st->history().back().author, std::string("user"));
    QVERIFY(!first->project.score.tracks[0].locked);  // an older version stays as it was
    QCOMPARE(QString::fromStdString(st->approve(approvalFor(*waiting.pending)).error.code), QString("orch.state.stale"));
    expectStageRefused(*st, txRequest(*st->current(), {program(song.tracks[0].name, 33)}), "orch.state.mgl");

    song.tracks[0].locked = false;
    QVERIFY(st->takeLocks(song).ok());
    QCOMPARE(toJson(st->current()->project.score).dump(), toJson(first->project.score).dump());
    QCOMPARE(st->current()->sequence, std::uint64_t(3));

    orch::StateLimits one;
    one.maxHistory = 1;
    auto full = makeState(one);
    Composition other = full->current()->project.score;
    other.tracks[0].locked = true;
    QCOMPARE(QString::fromStdString(full->takeLocks(other).error.code), QString("orch.state.limit"));
    QCOMPARE(full->current()->sequence, std::uint64_t(1));
}

void TestOrchState::lockInvariantOracle() {
    const Composition base = project().score;
    Composition locked = base;
    locked.tracks[0].notes[0].locked = true;
    locked.chords[2].locked = true;
    locked.sections[1].locked = true;
    locked.tracks[2].locked = true;
    QVERIFY(orch::lockViolations(locked, locked).empty());
    {  // locked note moved
        Composition a = locked;
        a.tracks[0].notes[0].pitch += 1;
        QCOMPARE(orch::lockViolations(locked, a), std::vector<std::string>{"note:" + std::to_string(locked.tracks[0].notes[0].id)});
    }
    {  // locked note removed
        Composition a = locked;
        a.tracks[0].notes.erase(a.tracks[0].notes.begin());
        QCOMPARE(orch::lockViolations(locked, a).size(), std::size_t(1));
    }
    {  // locked chord changed; it lies in the locked CHORUS, whose bar range is locked too (Round 5 fix)
        Composition a = locked;
        a.chords[2].symbol = "Am";
        QCOMPARE(orch::lockViolations(locked, a), (std::vector<std::string>{"chord:2", "section:CHORUS"}));
        Composition open = a;
        Composition base2 = locked;
        base2.sections[1].locked = false;
        open.sections[1].locked = false;
        QCOMPARE(orch::lockViolations(base2, open), std::vector<std::string>{"chord:2"});
    }
    {  // locked section changed
        Composition a = locked;
        a.sections[1].energy = 0.1;
        QCOMPARE(orch::lockViolations(locked, a), std::vector<std::string>{"section:CHORUS"});
    }
    {  // locked track changed or removed
        Composition a = locked;
        a.tracks[2].program += 1;
        QCOMPARE(orch::lockViolations(locked, a), std::vector<std::string>{"track:" + locked.tracks[2].name});
        a.tracks.pop_back();
        // removing the track also removes its notes in the locked CHORUS bars (Round 5 fix)
        QCOMPARE(orch::lockViolations(locked, a), (std::vector<std::string>{"track:" + locked.tracks[2].name, "section:CHORUS"}));
        QVERIFY(orch::lockViolations(locked, a, {"track:" + locked.tracks[2].name, "section:CHORUS"}).empty());  // user-exempted
    }
    {  // unlocked material may change freely
        Composition a = locked;
        a.tracks[1].program += 1;
        a.chords[0].symbol = "Am";
        QVERIFY(orch::lockViolations(locked, a).empty());
    }
}

void TestOrchState::authorRules() {
    auto st = makeState();
    // roles cannot lock or unlock
    expectStageRefused(*st, lockRequest(*st->current(), lockTrack("BASS"), "lead_composer"), "orch.state.not_permitted");
    // a role cannot edit or remove a user-owned constraint, nor create one owned by the user
    {
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::ConstraintUpdate);
        r.constraintEdits.push_back({orch::ConstraintEdit::Op::Upsert, constraint("tempo_target", orch::ConstraintKind::Tempo, "140 bpm")});
        expectStageRefused(*st, r, "orch.state.not_permitted");
        r.constraintEdits = {{orch::ConstraintEdit::Op::Remove, constraint("mood", orch::ConstraintKind::Mood, "x")}};
        expectStageRefused(*st, r, "orch.state.not_permitted");
        r.constraintEdits = {{orch::ConstraintEdit::Op::Upsert, constraint("genre", orch::ConstraintKind::Genre, "ambient", true, "user")}};
        expectStageRefused(*st, r, "orch.state.not_permitted");
    }
    // a role may add and change its own constraints; the user may change anything
    {
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::ConstraintUpdate);
        r.constraintEdits.push_back({orch::ConstraintEdit::Op::Upsert, constraint("form", orch::ConstraintKind::Form, "verse chorus", false, "lead_composer")});
        auto s = commit(*st, r);
        QVERIFY(s);
        QCOMPARE(s->constraints.size(), std::size_t(3));
        QCOMPARE(s->contentRevision, st->snapshotAt(1)->contentRevision);  // constraints are not score content
        auto u = orch::requestOn(*s, "user", orch::ChangeKind::ConstraintUpdate);
        u.constraintEdits.push_back({orch::ConstraintEdit::Op::Remove, constraint("form", orch::ConstraintKind::Form, "")});
        auto s2 = commit(*st, u);
        QVERIFY(s2);
        QCOMPARE(s2->constraints.size(), std::size_t(2));
    }
    // invalid authors
    expectStageRefused(*st, txRequest(*st->current(), {program("BASS", 40)}, "Lead Composer"), "orch.state.invalid_request");
    expectStageRefused(*st, txRequest(*st->current(), {program("BASS", 40)}, ""), "orch.state.invalid_request");
}

void TestOrchState::constraintValidation() {
    auto bad = [](orch::IntentConstraint c) {
        auto r = orch::CompositionState::create(project(), {std::move(c)});
        return r.ok() ? std::string() : r.error.code;
    };
    QCOMPARE(bad(constraint("ok_id", orch::ConstraintKind::Tempo, "")), std::string("orch.state.bad_constraint"));
    QCOMPARE(bad(constraint("ok_id", orch::ConstraintKind::Tempo, std::string(501, 'x'))), std::string("orch.state.bad_constraint"));
    QCOMPARE(bad(constraint("bad id", orch::ConstraintKind::Tempo, "96")), std::string("orch.state.bad_constraint"));
    QCOMPARE(bad(constraint("ok_id", orch::ConstraintKind::Tempo, "96", true, "Not A Role")), std::string("orch.state.bad_constraint"));
    QCOMPARE(bad(constraint("ok_id", orch::ConstraintKind::Tempo, std::string(500, 'x'))), std::string());
    {
        auto r = orch::CompositionState::create(project(), {constraint("a", orch::ConstraintKind::Mood, "x"), constraint("a", orch::ConstraintKind::Mood, "y")});
        QCOMPARE(r.error.code, std::string("orch.state.bad_constraint"));  // duplicate id
    }
    {  // constraint cap
        orch::StateLimits lim;
        lim.maxConstraints = 2;
        auto r = orch::CompositionState::create(project(), {constraint("a", orch::ConstraintKind::Mood, "x"), constraint("b", orch::ConstraintKind::Mood, "y"),
                                                            constraint("c", orch::ConstraintKind::Mood, "z")}, lim);
        QCOMPARE(r.error.code, std::string("orch.state.limit"));
    }
    for (int k = 0; k <= static_cast<int>(orch::ConstraintKind::Other); ++k) {
        const auto kind = static_cast<orch::ConstraintKind>(k);
        QCOMPARE(orch::constraintKindFromName(orch::constraintKindName(kind)), std::optional<orch::ConstraintKind>(kind));
    }
    QVERIFY(!orch::constraintKindFromName("loudness").has_value());
}

void TestOrchState::emptyChangeRefused() {
    auto st = makeState();
    auto s = st->current();
    {  // identical constraint
        auto r = orch::requestOn(*s, "user", orch::ChangeKind::ConstraintUpdate);
        r.constraintEdits.push_back({orch::ConstraintEdit::Op::Upsert, s->constraints[0]});
        expectStageRefused(*st, r, "orch.state.empty_change");
    }
    {  // identical plan
        auto r = orch::requestOn(*s, "lead_composer", orch::ChangeKind::PlanRevision);
        r.plan = s->project.plan;
        r.seed = 7;
        expectStageRefused(*st, r, "orch.state.empty_change");
    }
    {  // program already set in plan and score (the first adjustment also records it in the plan)
        QVERIFY(commit(*st, txRequest(*s, {program("BASS", 40)})));
        s = st->current();
        auto r = txRequest(*s, {program("BASS", 40)});
        expectStageRefused(*st, r, "orch.state.empty_change");
    }
    {  // lock that is already in place: no change
        auto r = lockRequest(*s, lockTrack("BASS", false));
        expectStageRefused(*st, r, "orch.state.empty_change");
    }
    {  // requests without payload are invalid
        auto r = orch::requestOn(*s, "user", orch::ChangeKind::PlanRevision);
        expectStageRefused(*st, r, "orch.state.invalid_request");
        auto t = orch::requestOn(*s, "user", orch::ChangeKind::Transaction);
        expectStageRefused(*st, t, "orch.state.invalid_request");
    }
}

void TestOrchState::planRevisionCompilesOverBase() {
    auto st = makeState();
    {  // no locks: a tempo change compiles fresh (new time map)
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::PlanRevision);
        mgl::Document d = st->current()->project.plan;
        d.tempos[0].bpm = 120;
        r.plan = d;
        auto s = commit(*st, r);
        QVERIFY(s);
        QCOMPARE(s->timeline.tempos, std::vector<double>{120.0});
        QCOMPARE(s->project.score.timeMap.bpmAt(0), 120.0);
    }
    // lock a BASS note, then revise the plan's section energy: compiled over the base, the locked note is kept
    const Track* bass = track(st->current()->project.score, "BASS");
    QVERIFY(bass && !bass->notes.empty());
    const Note keep = bass->notes[0];
    orch::LockEdit note;
    note.target = orch::LockTarget::Note;
    note.noteId = keep.id;
    QVERIFY(commit(*st, lockRequest(*st->current(), note)));
    {  // a tempo change would recompile without the base and lose the locked note: refused
        auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::PlanRevision);
        mgl::Document d = st->current()->project.plan;
        d.tempos[0].bpm = 132;
        r.plan = d;
        expectStageRefused(*st, r, "orch.state.lock_violation");
    }
    auto r = orch::requestOn(*st->current(), "lead_composer", orch::ChangeKind::PlanRevision);
    mgl::Document d = st->current()->project.plan;
    d.sections[1].energy = 0.95;
    r.plan = d;
    r.seed = 11;
    r.constraintEdits.push_back({orch::ConstraintEdit::Op::Upsert, constraint("narrative", orch::ConstraintKind::Narrative, "calm verse, brighter chorus", false, "lead_composer")});
    auto s = commit(*st, r);
    QVERIFY(s);
    QCOMPARE(s->timeline.sections[1].energy, 0.95);
    const Track* nb = track(s->project.score, "BASS");
    QVERIFY(std::any_of(nb->notes.begin(), nb->notes.end(), [&](const Note& n) {
        return n.id == keep.id && n.locked && n.pitch == keep.pitch && n.start == keep.start && n.duration == keep.duration;
    }));
    QCOMPARE(s->constraints.size(), std::size_t(3));
    QCOMPARE(st->history().back().kind, std::string("plan_revision"));
}

void TestOrchState::approvedEqualsPreview() {
    auto st = makeState();
    auto stg = st->stage(txRequest(*st->current(), {program("BASS", 40), program("MEL", 5)}));
    QVERIFY(stg.ok());
    QCOMPARE(stg.pending->preview.diff.tracksChanged.size(), std::size_t(2));
    auto c = st->approve(approvalFor(*stg.pending));
    QVERIFY(c.ok());
    QCOMPARE(c.snapshot->contentRevision, stg.pending->preview.resultRevision);
    QCOMPARE(st->history().back().summary, stg.pending->preview.summary);
}

void TestOrchState::historyAppendOnly() {
    auto st = makeState();
    for (int i = 0; i < 3; ++i) QVERIFY(commit(*st, txRequest(*st->current(), {program("BASS", 60 + i)})));
    auto h = st->history();
    QCOMPARE(h.size(), std::size_t(4));
    QCOMPARE(h[0].kind, std::string("initial"));
    for (std::size_t i = 0; i < h.size(); ++i) {
        QCOMPARE(h[i].sequence, std::uint64_t(i + 1));
        QCOMPARE(h[i].parent, std::uint64_t(i));
        QCOMPARE(h[i].contentRevision, st->snapshotAt(h[i].sequence)->contentRevision);
    }
    QCOMPARE(h[1].author, std::string("user"));
    QCOMPARE(h[1].rationale, std::string("test change"));
    QVERIFY(!h[1].summary.empty());
}

void TestOrchState::revertRestoresExactly() {
    auto st = makeState();
    auto s1 = st->current();
    QVERIFY(commit(*st, txRequest(*s1, {program("BASS", 40)})));
    QVERIFY(commit(*st, txRequest(*st->current(), {program("MEL", 9)})));
    auto r = orch::requestOn(*st->current(), "user", orch::ChangeKind::Revert);
    r.revertTo = 1;
    r.rationale = "back to the first draft";
    auto s = commit(*st, r);
    QVERIFY(s);
    QCOMPARE(s->sequence, std::uint64_t(4));
    QCOMPARE(s->contentRevision, s1->contentRevision);
    QCOMPARE(mgl::dumpCanonical(s->project.plan), mgl::dumpCanonical(s1->project.plan));
    QCOMPARE(toJson(s->project.score).dump(), toJson(s1->project.score).dump());
    QCOMPARE(st->history().size(), std::size_t(4));
    QCOMPARE(st->history().back().kind, std::string("revert"));
    // reverting to the current content is empty
    auto again = orch::requestOn(*s, "user", orch::ChangeKind::Revert);
    again.revertTo = 1;
    expectStageRefused(*st, again, "orch.state.empty_change");
}

void TestOrchState::revertEvictedRefused() {
    orch::StateLimits lim;
    lim.retainedSnapshots = 1;
    auto st = makeState(lim);
    for (int i = 0; i < 4; ++i) QVERIFY(commit(*st, txRequest(*st->current(), {program("BASS", 60 + i)})));
    QVERIFY(st->snapshotAt(1));  // the initial snapshot is always retained
    QVERIFY(!st->snapshotAt(2));
    QVERIFY(!st->snapshotAt(3));
    QVERIFY(st->snapshotAt(4));  // most recent non-current
    QVERIFY(st->snapshotAt(5));  // current
    auto r = orch::requestOn(*st->current(), "user", orch::ChangeKind::Revert);
    r.revertTo = 2;
    expectStageRefused(*st, r, "orch.state.evicted");
    r.revertTo = 99;
    expectStageRefused(*st, r, "orch.state.evicted");
}

void TestOrchState::boundsRefused() {
    orch::StateLimits lim;
    lim.maxPending = 2;
    auto st = makeState(lim);
    QVERIFY(st->stage(txRequest(*st->current(), {program("BASS", 40)})).ok());
    QVERIFY(st->stage(txRequest(*st->current(), {program("BASS", 41)})).ok());
    expectStageRefused(*st, txRequest(*st->current(), {program("BASS", 42)}), "orch.state.limit");
    auto r = txRequest(*st->current(), {program("BASS", 43)});
    r.rationale = std::string(2001, 'x');
    expectStageRefused(*st, r, "orch.state.limit");
    orch::StateLimits zero;
    zero.retainedSnapshots = 0;
    QCOMPARE(orch::CompositionState::create(project(), {}, zero).error.code, std::string("orch.state.limit"));
    zero.retainedSnapshots = 257;
    QCOMPARE(orch::CompositionState::create(project(), {}, zero).error.code, std::string("orch.state.limit"));
}

void TestOrchState::summaryJsonDeterministic() {
    auto a = makeState();
    auto b = makeState();
    QCOMPARE(dump(*a->current()), dump(*b->current()));
    const Json j = orch::snapshotToJson(*a->current());
    QCOMPARE(j["sequence"].asInt(), std::int64_t(1));
    QCOMPARE(j["content_revision"].asString(), a->current()->contentRevision);
    QVERIFY(j["motifs"].isArray());
    QVERIFY(j["timeline"].isObject());
    QVERIFY(j["constraints"].isArray());
    QVERIFY(j["locks"].isObject());
    const std::string text = j.dump();
    QVERIFY(text.find(":\\\\") == std::string::npos);  // no Windows paths
    QVERIFY(text.find("Users") == std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_orch_state, TestOrchState)
#include "test_orch_state.moc"
