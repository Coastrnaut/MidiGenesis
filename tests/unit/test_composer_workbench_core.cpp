// MG-293 composer workbench core: plan storage, fingerprint, lock digest, offline proposals, preview without mutation,
// revise, and the approval gate. Oracles are independent: direct MGL calls (parseText, compile, applyTransaction on a
// separately built project) and hand-written expectations from the original fixture
// tests/fixtures/mgl/workbench/plan.mgl (harmony bar 2 locked in the plan). Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <QFile>

#include <algorithm>
#include <set>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/workbench.h"

using namespace mg;
namespace wb = mg::orch::wb;
namespace mgl = mg::mgl;

namespace {
std::string readFixture() {
    QFile f(QStringLiteral(MG_FIXTURE_DIR) + "/mgl/workbench/plan.mgl");
    if (!f.open(QIODevice::ReadOnly)) qFatal("fixture missing");
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition loaded(std::uint64_t seed = 5) {
    auto r = wb::loadPlan(readFixture(), seed);
    if (!r.ok()) qFatal("load failed");
    return *r.composition;
}
Track* track(Composition& c, const std::string& n) {
    for (auto& t : c.tracks)
        if (t.name == n) return &t;
    return nullptr;
}
// Locks: PAD track locked, first BASS note locked (plan locks harmony bar 2).
Composition lockedPiece() {
    Composition c = loaded();
    track(c, "PAD")->locked = true;
    auto* b = track(c, "BASS");
    if (b && !b->notes.empty()) b->notes[0].locked = true;
    return c;
}
bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code; });
}
const wb::Proposal* byRole(const wb::ProposalSet& s, const std::string& role) {
    for (const auto& p : s.proposals)
        if (p.role == role) return &p;
    return nullptr;
}
}  // namespace

class TestComposerWorkbenchCore : public QObject {
    Q_OBJECT
private slots:
    void loadStoresPlanAndMatchesCompiler();
    void invalidPlanRefused();
    void fingerprintIsRevision();
    void lockDigestTracksLocks();
    void lockDigestTracksLockedBars();      // MG-3933
    void lockedBarsRefuseProposals();       // MG-3933
    void songsWithoutBarLocksAreAsBefore();  // MG-3933
    void proposalsOfflineDeterministicAndLockFree();
    void previewDoesNotMutateAndMatchesOracle();
    void reviseRules();
    void revisedOntoLockedChordRefused();
    void approvalGate();
    void noPlan();
};

void TestComposerWorkbenchCore::loadStoresPlanAndMatchesCompiler() {
    const std::string text = readFixture();
    auto r = wb::loadPlan(text, 5);
    QVERIFY(r.ok());
    QVERIFY(r.composition->metadata.count(wb::kPlanMetadataKey) == 1);
    // oracle: direct compile of the parsed plan with the same seed; scores equal apart from the stored plan
    auto parsed = mgl::parseText(text);
    QVERIFY(parsed.ok());
    mgl::CompileOptions o;
    o.seed = 5;
    auto c = mgl::compile(*parsed.document, o);
    QVERIFY(c.ok());
    Composition got = *r.composition;
    got.metadata.erase(wb::kPlanMetadataKey);
    QCOMPARE(dump(got), dump(*c.composition));
    // stored plan text is canonical and reloads to the same plan
    auto st = wb::planState(*r.composition);
    QVERIFY(st.hasPlan && st.project);
    QCOMPARE(mgl::dumpCanonical(st.project->plan), mgl::dumpCanonical(*parsed.document));
    // the plan's chord lock reaches the score (bar 2 = second chord event)
    QVERIFY(r.composition->chords.size() >= 2);
    QVERIFY(r.composition->chords[1].locked);
}

void TestComposerWorkbenchCore::invalidPlanRefused() {
    Composition cur = loaded();
    const std::string before = dump(cur);
    auto r = wb::loadPlan("MGL 1\nTRACK {", 1, &cur);
    QVERIFY(!r.ok());
    QVERIFY(!r.diagnostics.empty());
    QCOMPARE(dump(cur), before);
}

void TestComposerWorkbenchCore::fingerprintIsRevision() {
    Composition c = loaded();
    auto st = wb::planState(c);
    QCOMPARE(wb::fingerprint(c), mgl::revisionOf(*st.project));
    Composition d = c;
    d.tracks[0].notes[0].velocity = d.tracks[0].notes[0].velocity == 1 ? 2 : 1;
    QVERIFY(wb::fingerprint(d) != wb::fingerprint(c));
    Composition bare;
    QVERIFY(wb::fingerprint(bare).rfind("r1-noplan-", 0) == 0);
}

void TestComposerWorkbenchCore::lockDigestTracksLocks() {
    Composition c = lockedPiece();
    const std::string d0 = wb::lockDigest(c);
    Composition u = c;  // unlocked note change: digest unchanged
    auto* mel = track(u, "MEL");
    QVERIFY(mel && !mel->notes.empty());
    mel->notes[0].velocity = mel->notes[0].velocity == 1 ? 2 : 1;
    QCOMPARE(wb::lockDigest(u), d0);
    Composition l = c;  // locked note change: digest changes
    track(l, "BASS")->notes[0].pitch += 1;
    QVERIFY(wb::lockDigest(l) != d0);
    Composition t = c;  // locked track property change
    track(t, "PAD")->program = (track(t, "PAD")->program + 1) % 128;
    QVERIFY(wb::lockDigest(t) != d0);
    Composition ch = c;  // locked chord change
    ch.chords[1].symbol = "Em";
    QVERIFY(wb::lockDigest(ch) != d0);
    QVERIFY(wb::lockSnapshot(c).find("\"PAD\"") != std::string::npos);
}

namespace {
constexpr Tick kBar = 384;  // the fixture has 96 ticks in a quarter note
// A region lock on bars 3 and 4 of `name`, which are section B of the fixture.
Composition withRegion(Composition c, const std::string& name, const std::string& aspect = "all") {
    RegionLock l;
    l.id = "rl1";
    l.start = 2 * kBar;
    l.end = 4 * kBar;
    l.tracks = {track(c, name)->id};
    l.aspect = aspect;
    if (aspect != "all") l.kinds = kRegionNotes;
    l.reason = "approved riff";
    if (!setRegionLocks(c, {l}).ok()) qFatal("region lock refused");
    return c;
}
Composition withSectionB(Composition c) {
    c.sections[1].locked = true;
    return c;
}
Note& noteAt(Composition& c, const std::string& name, Tick from) {
    auto& notes = track(c, name)->notes;
    const auto it = std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return n.start >= from; });
    if (it == notes.end()) qFatal("no note there");
    return *it;
}
}  // namespace

// AC-3: the record changes with the protected music in locked bars and with the region locks themselves, not with others.
void TestComposerWorkbenchCore::lockDigestTracksLockedBars() {
    const Composition plain = loaded();
    for (const Composition& locked : {withRegion(plain, "BASS"), withSectionB(plain)}) {
        const std::string was = wb::lockDigest(locked);
        QVERIFY(was != wb::lockDigest(plain));
        Composition inside = locked;
        noteAt(inside, "BASS", 2 * kBar).velocity -= 1;
        QVERIFY(wb::lockDigest(inside) != was);
        Composition outside = locked;
        noteAt(outside, "BASS", 0).velocity -= 1;
        QCOMPARE(wb::lockDigest(outside), was);
        Composition controller = locked;
        track(controller, "BASS")->controls.push_back({2 * kBar + 10, ControlType::ControlChange, 64, 127});
        QVERIFY(wb::lockDigest(controller) != was);
    }
    Composition other = withRegion(plain, "BASS");  // another track in the same bars
    noteAt(other, "PAD", 2 * kBar).velocity -= 1;
    QCOMPARE(wb::lockDigest(other), wb::lockDigest(withRegion(plain, "BASS")));

    Composition changed = withRegion(plain, "BASS");
    auto locks = regionLocksOf(changed).value();
    locks[0].reason = "another reason";
    QVERIFY(setRegionLocks(changed, locks).ok());
    QVERIFY(wb::lockDigest(changed) != wb::lockDigest(withRegion(plain, "BASS")));
    QVERIFY(setRegionLocks(changed, {}).ok());
    QCOMPARE(wb::lockDigest(changed), wb::lockDigest(plain));
    changed.metadata[kRegionLocksKey] = "not a list";
    QVERIFY(wb::lockDigest(changed) != wb::lockDigest(plain));

    // a lock on the timing lets the loudness change, a lock on the content lets a note move
    for (const std::string aspect : {"time", "edit"}) {
        const Composition locked = withRegion(plain, "BASS", aspect);
        Composition louder = locked, moved = locked;
        noteAt(louder, "BASS", 2 * kBar).velocity -= 1;
        noteAt(moved, "BASS", 2 * kBar).duration -= 1;
        QCOMPARE(wb::lockDigest(louder) == wb::lockDigest(locked), aspect == "time");
        QCOMPARE(wb::lockDigest(moved) == wb::lockDigest(locked), aspect == "edit");
    }
}

// AC-2: loudness, transpose and a phrase made anew, against a region lock and against a locked section.
void TestComposerWorkbenchCore::lockedBarsRefuseProposals() {
    const auto adjust = [](const std::string& name) {
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::AdjustTrack;
        op.track = name;
        return op;
    };
    const auto phrase = [](const std::string& section) {
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::RegeneratePhrase;
        op.track = "BASS";
        op.section = section;
        op.seed = 77;
        return op;
    };
    mgl::TxOp softer = adjust("BASS"), higher = adjust("BASS");
    softer.velocityOffset = -8;
    higher.transpose = 1;

    const Composition region = withRegion(loaded(), "BASS"), section = withSectionB(loaded());
    for (const Composition* song : {&region, &section}) {
        const std::string before = dump(*song);
        const std::string lockName = song == &region ? "region lock rl1" : "section 'B'";
        wb::Proposal p;
        p.id = "p1";
        p.transaction.baseRevision = wb::fingerprint(*song);
        for (const mgl::TxOp& op : {softer, higher, phrase("B")}) {
            p.transaction.ops = {op};
            const auto pv = wb::preview(*song, p, false);
            QVERIFY(!pv.ok && !pv.candidate);
            QCOMPARE(pv.diagnostics.size(), std::size_t{1});
            QVERIFY2(pv.diagnostics[0].message.find(lockName) != std::string::npos, pv.diagnostics[0].message.c_str());
            QCOMPARE(wb::approvedComposition(*song, p, pv).error().code, std::string("workbench.refused_preview"));
        }
        // a candidate that says it was compared is asked again
        wb::Preview forged;
        forged.proposalId = p.id;
        forged.ok = true;
        forged.beforeRevision = wb::fingerprint(*song);
        forged.txDigest = wb::transactionDigest(p.transaction);
        forged.candidate = *song;
        noteAt(*forged.candidate, "BASS", 2 * kBar).velocity -= 1;
        const auto refused = wb::approvedComposition(*song, p, forged);
        QCOMPARE(refused.error().code, std::string("workbench.lock_changed"));
        QVERIFY2(refused.error().message.find(lockName) != std::string::npos, refused.error().message.c_str());

        p.transaction.ops = {phrase("A")};  // outside the locked bars
        const auto pv = wb::preview(*song, p, false);
        QVERIFY2(pv.ok, pv.diagnostics.empty() ? "" : pv.diagnostics[0].message.c_str());
        const auto approved = wb::approvedComposition(*song, p, pv);
        QVERIFY(approved.ok());
        QCOMPARE(dump(approved.value()), dump(*pv.candidate));
        QCOMPARE(dump(*song), before);

        const auto offered = wb::offlineProposals(*song, 7);  // FR-008
        QVERIFY(!offered.proposals.empty());
        for (const auto& o : offered.proposals) QVERIFY2(wb::preview(*song, o, false).ok, o.title.c_str());
    }
}

// AC-4: nothing changes for songs without locked bars.
void TestComposerWorkbenchCore::songsWithoutBarLocksAreAsBefore() {
    const std::string text = readFixture();
    const auto compiled = [&](const Composition* base) {
        mgl::CompileOptions o;
        o.seed = 9;
        o.base = base;
        auto r = mgl::compile(*mgl::parseText(text).document, o);
        if (!r.ok()) qFatal("compile failed");
        return dump(*r.composition);
    };
    const auto byWorkbench = [&](const Composition& song) {
        auto r = wb::loadPlan(text, 9, &song);
        if (!r.ok()) qFatal("load failed");
        r.composition->metadata.erase(wb::kPlanMetadataKey);
        return dump(*r.composition);
    };
    Composition plain = loaded();
    for (auto& ch : plain.chords) ch.locked = false;  // the plan locks bar 2
    QCOMPARE(byWorkbench(plain), compiled(nullptr));
    Composition trackLock = plain, noteLock = plain, chordLock = plain;
    track(trackLock, "PAD")->locked = true;
    track(noteLock, "BASS")->notes[0].locked = true;
    chordLock.chords[1].locked = true;
    for (const Composition* song : {&trackLock, &noteLock, &chordLock}) {
        QCOMPARE(byWorkbench(*song), compiled(song));
        const auto record = Json::parse(wb::lockSnapshot(*song));
        QVERIFY(record.ok());
        QCOMPARE(record.value().asObject().size(), std::size_t{5});
        for (const char* key : {"tracks", "notes", "chords", "sections", "planLocks"}) QVERIFY(record.value().contains(key));
    }
}

void TestComposerWorkbenchCore::proposalsOfflineDeterministicAndLockFree() {
    Composition c = lockedPiece();
    const std::string before = dump(c);
    auto a = wb::offlineProposals(c, 7);
    auto b = wb::offlineProposals(c, 7);
    QCOMPARE(dump(c), before);
    QVERIFY(!a.proposals.empty());
    QVERIFY(a.proposals.size() <= wb::kMaxProposals);
    QCOMPARE(a.proposals.size(), b.proposals.size());
    std::set<std::string> roles;
    for (std::size_t i = 0; i < a.proposals.size(); ++i) {
        const auto& p = a.proposals[i];
        QCOMPARE(wb::transactionDigest(p.transaction), wb::transactionDigest(b.proposals[i].transaction));
        QVERIFY(orch::findRoleProfile(p.role) != nullptr);
        QCOMPARE(p.provenance.source, orch::ProvenanceSource::Offline);
        QCOMPARE(QString::fromStdString(p.provenance.label()), QStringLiteral("offline algorithmic (no model)"));
        QCOMPARE(p.transaction.baseRevision, wb::fingerprint(c));
        roles.insert(p.role);
        auto pv = wb::preview(c, p, false);
        QVERIFY2(pv.ok, p.id.c_str());
        QCOMPARE(wb::lockDigest(*pv.candidate), wb::lockDigest(c));
        for (const auto& op : p.transaction.ops) {
            QVERIFY(op.track != "PAD");                                    // locked track never targeted
            if (op.kind == mgl::TxOpKind::ReviseChord) QVERIFY(op.bar != 2);  // locked plan bar never targeted
        }
    }
    QVERIFY(roles.count("harmony_specialist"));
    QVERIFY(roles.count("expression_specialist"));
    QVERIFY(roles.count("rhythm_specialist"));
    QVERIFY(roles.count("revision_specialist"));
    // every track locked: no track proposals
    Composition all = c;
    for (auto& t : all.tracks) t.locked = true;
    for (const auto& p : wb::offlineProposals(all, 7).proposals)
        for (const auto& op : p.transaction.ops) QCOMPARE(op.kind, mgl::TxOpKind::ReviseChord);
}

void TestComposerWorkbenchCore::previewDoesNotMutateAndMatchesOracle() {
    Composition c = lockedPiece();
    const std::string before = dump(c);
    auto set = wb::offlineProposals(c, 7);
    const auto* p = byRole(set, "harmony_specialist");
    QVERIFY(p);
    auto pv = wb::preview(c, *p);
    QVERIFY(pv.ok);
    QCOMPARE(dump(c), before);
    QCOMPARE(pv.beforeRevision, wb::fingerprint(c));
    QCOMPARE(pv.afterRevision, wb::fingerprint(*pv.candidate));
    QVERIFY(!pv.diff.empty());
    QVERIFY(!pv.currentCritic.basis.empty() || !pv.currentCritic.error.empty());
    QVERIFY(!pv.candidateCritic.basis.empty() || !pv.candidateCritic.error.empty());
    // oracle: independent project built from the stored plan text, transaction applied directly
    auto parsed = mgl::parseText(c.metadata.at(wb::kPlanMetadataKey));
    QVERIFY(parsed.ok());
    mgl::Project q{*parsed.document, c};
    auto rec = mgl::applyTransaction(q, p->transaction);
    QVERIFY(rec.ok);
    Composition want = q.score;
    want.metadata[wb::kPlanMetadataKey] = *mgl::formatText(q.plan).text;
    QCOMPARE(dump(*pv.candidate), dump(want));
    QCOMPARE(pv.diff.chordsChanged, rec.diff.chordsChanged);
    // empty proposal refused
    wb::Proposal empty = *p;
    empty.transaction.ops.clear();
    auto pe = wb::preview(c, empty, false);
    QVERIFY(!pe.ok);
    QVERIFY(hasCode(pe.diagnostics, "workbench.empty_proposal"));
}

void TestComposerWorkbenchCore::reviseRules() {
    Composition c = lockedPiece();
    auto set = wb::offlineProposals(c, 7);
    wb::Proposal p = *byRole(set, "expression_specialist");
    const std::string d0 = wb::transactionDigest(p.transaction);
    wb::OpRevision r;
    r.op = 99;
    r.velocityOffset = 4;
    QCOMPARE(wb::revise(p, r).error().code, std::string("workbench.revise.bad_op"));
    r.op = 0;
    r.velocityOffset = 400;
    QCOMPARE(wb::revise(p, r).error().code, std::string("workbench.revise.range"));
    r.velocityOffset.reset();
    r.chords = std::vector<std::string>{"F"};
    QCOMPARE(wb::revise(p, r).error().code, std::string("workbench.revise.not_applicable"));
    QCOMPARE(wb::transactionDigest(p.transaction), d0);  // unchanged on error
    wb::OpRevision ok;
    ok.velocityOffset = -20;
    QVERIFY(wb::revise(p, ok).ok());
    QCOMPARE(*p.transaction.ops[0].velocityOffset, -20);
    QVERIFY(wb::transactionDigest(p.transaction) != d0);
    wb::OpRevision rm;
    rm.remove = true;
    QVERIFY(wb::revise(p, rm).ok());
    QVERIFY(p.transaction.ops.empty());
}

void TestComposerWorkbenchCore::revisedOntoLockedChordRefused() {
    Composition c = lockedPiece();
    const std::string before = dump(c);
    auto set = wb::offlineProposals(c, 7);
    wb::Proposal p = *byRole(set, "harmony_specialist");
    wb::OpRevision r;
    r.bar = 2;
    QVERIFY(wb::revise(p, r).ok());
    auto pv = wb::preview(c, p, false);
    QVERIFY(!pv.ok);
    QVERIFY(hasCode(pv.diagnostics, "mgl.tx.locked_chord"));
    QVERIFY(!pv.candidate);
    QCOMPARE(dump(c), before);
    auto ap = wb::approvedComposition(c, p, pv);
    QVERIFY(!ap.ok());
    QCOMPARE(ap.error().code, std::string("workbench.refused_preview"));
}

void TestComposerWorkbenchCore::approvalGate() {
    Composition c = lockedPiece();
    auto set = wb::offlineProposals(c, 7);
    wb::Proposal p = *byRole(set, "revision_specialist");
    QCOMPARE(wb::approvedComposition(c, p, std::nullopt).error().code, std::string("workbench.no_preview"));
    auto pv = wb::preview(c, p, false);
    QVERIFY(pv.ok);
    auto ok = wb::approvedComposition(c, p, pv);
    QVERIFY(ok.ok());
    QCOMPARE(dump(ok.value()), dump(*pv.candidate));
    QCOMPARE(wb::lockDigest(ok.value()), wb::lockDigest(c));
    // piece changed since preview: stale
    Composition moved = c;
    track(moved, "MEL")->notes[0].velocity = track(moved, "MEL")->notes[0].velocity == 1 ? 2 : 1;
    QCOMPARE(wb::approvedComposition(moved, p, pv).error().code, std::string("workbench.stale_preview"));
    // proposal revised since preview: stale
    wb::Proposal q = p;
    wb::OpRevision r;
    r.op = q.transaction.ops.size() - 1;
    r.velocityOffset = -3;
    QVERIFY(wb::revise(q, r).ok());
    QCOMPARE(wb::approvedComposition(c, q, pv).error().code, std::string("workbench.stale_preview"));
    // a forged preview whose candidate changes locked material is refused
    wb::Preview forged = pv;
    track(*forged.candidate, "PAD")->program = (track(*forged.candidate, "PAD")->program + 1) % 128;
    QCOMPARE(wb::approvedComposition(c, p, forged).error().code, std::string("workbench.lock_changed"));
}

void TestComposerWorkbenchCore::noPlan() {
    Composition bare;
    auto st = wb::planState(bare);
    QVERIFY(!st.hasPlan);
    auto set = wb::offlineProposals(bare, 1);
    QVERIFY(set.proposals.empty());
    QVERIFY(!set.note.empty());
    Composition bad;
    bad.metadata[wb::kPlanMetadataKey] = "MGL 1\nTRACK {";
    auto bs = wb::planState(bad);
    QVERIFY(bs.hasPlan && !bs.project && !bs.diagnostics.empty());
    wb::Proposal p;
    p.id = "x";
    p.transaction.ops.push_back(mgl::TxOp{});
    auto pv = wb::preview(bare, p, false);
    QVERIFY(!pv.ok);
    QVERIFY(hasCode(pv.diagnostics, "workbench.no_plan"));
}

MG_QTEST_GUILESS_MAIN(test_composer_workbench_core, TestComposerWorkbenchCore)
#include "test_composer_workbench_core.moc"
