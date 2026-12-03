// MG-364 dependency invalidation: tasks and stored candidates become stale exactly when an upstream change (harmony,
// motif, lock, notes, constraint, plan) intersects their declared reads; unrelated work is retained untouched; stale
// labels are durable, append-only, idempotent and explain kind and bars/ids; stale candidates are not offered.
#include "mg_test_main.h"
#include <QtTest>

#include <map>
#include <optional>
#include <string>

#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::orch;

namespace {

constexpr Tick kBar = 1920;
const ws::UtcTime kAt{1700000000000};

Composition song() {
    Composition c;
    c.title = "Dependencies";
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}, {"chorus", "chorus", 8, 8, 0.7, 0.6, false}};
    for (int b = 0; b < 16; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.symbol = (b % 2) ? "G" : "C";
        ch.root = (b % 2) ? 7 : 0;
        ch.pitchClasses = (b % 2) ? std::vector<int>{7, 11, 2} : std::vector<int>{0, 4, 7};
        c.chords.push_back(ch);
    }
    c.motifs = {MotifDef{"hook", {0, 2, 4}, {480, 480, 960}, "test"}, MotifDef{"riff", {0, -1}, {240, 240}, "test"}};
    for (const char* name : {"Bass", "Drums", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 16; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = 40 + static_cast<int>(t.name.size());
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
std::vector<IntentConstraint> constraints(const char* tempo = "120") {
    return {IntentConstraint{"tempo", ConstraintKind::Tempo, tempo, false, kUserAuthor, ""}};
}
ws::RevisionEnvelope env(const Composition& c, const char* tempo = "120") { return ws::envelopeFromScore(c, constraints(tempo)).take(); }
Note& noteAt(Composition& c, const char* track, int bar) {
    for (auto& t : c.tracks)
        if (t.name == track)
            for (auto& n : t.notes)
                if (n.start == (bar - 1) * kBar) return n;
    qFatal("no note");
    return c.tracks[0].notes[0];
}

std::vector<InvalidationSubject> subjects() {
    const auto task = [] { return ws::processIdGenerator().next<ws::IdKind::Task>().take(); };
    ReadSet melody;
    melody.region = ReadRegion::bars(1, 8);
    melody.motifs = {"hook"};
    melody.harmony = true;
    melody.locks = true;
    melody.notes = true;
    melody.noteTracks = {"Lead"};
    ReadSet lead;
    lead.region = ReadRegion::bars(1, 4);
    lead.locks = true;
    lead.notes = true;
    lead.noteTracks = {"Lead"};
    std::vector<InvalidationSubject> s(7);
    s[0].reads = defaultReadSet("rhythm", ReadRegion::bars(1, 8));   // verse drums
    s[1].reads = defaultReadSet("bass", ReadRegion::bars(9, 16));    // chorus bass
    s[2].reads = defaultReadSet("harmony", ReadRegion::wholeSong());
    s[3].reads = defaultReadSet("review", ReadRegion::wholeSong());
    s[4].reads = melody;
    s[5].reads = lead;
    s[6].reads = defaultReadSet("review", ReadRegion::wholeSong());
    s[6].final = true;
    for (auto& x : s) x.task = task();
    return s;
}
// "S" stale, "R" retained, "-" skipped (final task), per subject.
std::string pattern(const InvalidationReport& r) {
    std::string out;
    for (const auto& v : r.verdicts) out += v.skipped ? '-' : (v.stale ? 'S' : 'R');
    return out;
}
bool hasReason(const InvalidationVerdict& v, const std::string& kind, const std::string& detail) {
    for (const auto& r : v.reasons)
        if (r.kind == kind && r.detail.find(detail) != std::string::npos) return true;
    return false;
}

}  // namespace

class DependencyInvalidationTest : public QObject {
    Q_OBJECT
private slots:
    void readSetJsonRoundTrip() {
        for (const char* kind : {"form", "harmony", "motif", "bass", "rhythm", "orchestration", "expression", "review", "unknown"}) {
            const auto r = defaultReadSet(kind, ReadRegion::bars(3, 6));
            const auto back = readSetFromJson(readSetToJson(r));
            QVERIFY2(back.ok() && back.value() == r, kind);
            QCOMPARE(readSetToJson(r)["schema"].asString(), std::string(kReadSetSchema));
        }
        QVERIFY(!readSetFromJson(Json::object()).ok());
    }

    void readSetsOfDurableSessionTasks() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto session = SessionService(store).create(cfg, planSongDag({{"verse", 1, 8}, {"chorus", 9, 16}}).take(), TaskActor::user()).take();
        for (const auto& t : session.tasks) {
            const ReadSet r = readSetFor(t);
            const ReadRegion region = t.region.song ? ReadRegion::wholeSong() : ReadRegion::bars(t.region.fromBar, t.region.toBar);
            QVERIFY2(r == defaultReadSet(taskKindName(t.kind), region), t.key.c_str());
        }
        // A stored explicit read set wins over the default.
        SessionTaskView narrowed = session.tasks.back();
        ReadSet explicitReads;
        explicitReads.region = ReadRegion::bars(9, 10);
        explicitReads.harmony = true;
        narrowed.record.readSet = readSetToJson(explicitReads).dump();
        QVERIFY(readSetFor(narrowed) == explicitReads);
    }

    void changeMatrix() {
        const Composition base = song();
        const auto before = env(base);
        const auto s = subjects();
        auto run = [&](const ws::RevisionEnvelope& after) { return evaluateInvalidation(s, upstreamChange(before, after)); };

        // Harmony: chord of bar 10.
        Composition harm = base;
        harm.chords[9].symbol = "Am";
        harm.chords[9].root = 9;
        harm.chords[9].pitchClasses = {9, 0, 4};
        auto r = run(env(harm));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("RSRSRR-"));
        QVERIFY(hasReason(r.verdicts[1], "harmony", "10"));

        // Motif "hook" redefined: readers of that motif or of all motifs.
        Composition mot = base;
        mot.motifs[0].degrees = {0, 3, 5};
        r = run(env(mot));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("SSRSSR-"));
        QVERIFY(hasReason(r.verdicts[4], "motif", "hook"));

        // Lock a Lead note in bar 3: every lock reader whose region covers bar 3.
        Composition lockNote = base;
        noteAt(lockNote, "Lead", 3).locked = true;
        r = run(env(lockNote));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("SRSSSS-"));
        QVERIFY(hasReason(r.verdicts[5], "lock", "note:"));

        // Lock the chord of bar 12.
        Composition lockChord = base;
        lockChord.chords[11].locked = true;
        r = run(env(lockChord));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("RSSSRR-"));
        QVERIFY(hasReason(r.verdicts[1], "lock", "chord:11"));

        // Lock the verse section (bars 1..8).
        Composition lockSec = base;
        lockSec.sections[0].locked = true;
        r = run(env(lockSec));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("SRSSSS-"));

        // Notes: a drum note in bar 2 (only readers of Drums notes in bar 2).
        Composition drums = base;
        noteAt(drums, "Drums", 2).pitch += 2;
        r = run(env(drums));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("SRRSRR-"));
        QVERIFY(hasReason(r.verdicts[0], "notes", "Drums@2"));

        // Constraint "tempo".
        r = run(env(base, "132"));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("SSSSRR-"));
        QVERIFY(hasReason(r.verdicts[2], "constraint", "tempo"));

        // Plan: readers of the plan only.
        UpstreamChange plan;
        plan.plan = true;
        r = evaluateInvalidation(s, plan);
        QCOMPARE(QString::fromStdString(pattern(r)), QString("RRSSRR-"));

        // No-op revision: nothing stale.
        QVERIFY(upstreamChange(before, env(base)).empty());
        r = run(env(base));
        QCOMPARE(QString::fromStdString(pattern(r)), QString("RRRRRR-"));
        QCOMPARE(r.staleCount(), std::size_t(0));
        QCOMPARE(r.retainedCount(), std::size_t(6));

        // An empty read set is never stale.
        InvalidationSubject empty;
        empty.task = s[0].task;
        QVERIFY(!evaluateInvalidation({empty}, upstreamChange(before, env(harm))).verdicts.front().stale);
    }

    void candidatesLabelledDurablyAndNotOffered() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const auto base = svc.snapshot("main").take();
        const auto bassTask = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const auto drumTask = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        const CandidateProvenance prov{"bass_specialist", "offline", "native", false};
        NotePatch bassPatch;
        bassPatch.add = {NoteAdd{"Bass", 45, 9 * kBar + 960, 240, 90}};
        auto bassCand = storeIngestedCandidate(svc, ws::processIdGenerator(), bassTask, prov, base,
                                               checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 9, 16, {"Bass"}), bassPatch), kAt);
        QVERIFY(bassCand.ok());
        NotePatch drumPatch;
        drumPatch.add = {NoteAdd{"Drums", 36, kBar + 960, 120, 100}};
        auto drumCand = storeIngestedCandidate(svc, ws::processIdGenerator(), drumTask, CandidateProvenance{"rhythm_specialist", "offline", "native", false},
                                               base, checkNotePatch(base.envelope.score, IngestScope::bars("rhythm_specialist", 1, 8, {"Drums"}), drumPatch), kAt);
        QVERIFY(drumCand.ok());
        // The person revises the chord of bar 10 on main.
        Composition edited = person.score();
        edited.chords[9].symbol = "Am";
        edited.chords[9].root = 9;
        edited.chords[9].pitchClasses = {9, 0, 4};
        QVERIFY(person.edit(edited, "chorus chord").ok());
        const auto head = svc.snapshot("main").take();
        const std::string branchesBefore = [&] {
            std::string d;
            const auto bs = svc.branches().take();
            for (const auto& b : bs) d += b.name + (b.head ? b.head->str() : "") + ";";
            return d;
        }();
        auto bassReport = invalidateTaskCandidates(svc, ws::processIdGenerator(), bassTask, defaultReadSet("bass", ReadRegion::bars(9, 16)), head, kAt);
        QVERIFY2(bassReport.ok(), bassReport.ok() ? "" : bassReport.error().message.c_str());
        QCOMPARE(bassReport.value().staleCount(), std::size_t(1));
        QVERIFY(hasReason(bassReport.value().verdicts.front(), "harmony", "10"));
        auto drumReport = invalidateTaskCandidates(svc, ws::processIdGenerator(), drumTask, defaultReadSet("rhythm", ReadRegion::bars(1, 8)), head, kAt);
        QVERIFY(drumReport.ok());
        QCOMPARE(drumReport.value().staleCount(), std::size_t(0));
        // Offered: the drum candidate only; the bass candidate stays listed as history.
        QCOMPARE(offerableCandidates(svc, bassTask).take().size(), std::size_t(0));
        QCOMPARE(listCandidates(svc, bassTask).take().size(), std::size_t(1));
        QCOMPARE(offerableCandidates(svc, drumTask).take().size(), std::size_t(1));
        // Idempotent: a second pass writes nothing new.
        const auto eventsBefore = store.read().take()->events(1000).take().size();
        QVERIFY(invalidateTaskCandidates(svc, ws::processIdGenerator(), bassTask, defaultReadSet("bass", ReadRegion::bars(9, 16)), head, kAt).ok());
        QCOMPARE(store.read().take()->events(1000).take().size(), eventsBefore);
        // Durable: a reopened service sees the same label; no branch moved.
        auto reopened = ws::WorkspaceService::open(store).take();
        auto labels = staleLabels(reopened.store(), bassTask).take();
        QCOMPARE(labels.size(), std::size_t(1));
        QCOMPARE(labels.front().kind, InvalidationSubject::Kind::Candidate);
        QCOMPARE(labels.front().record, bassCand.value().recordHash);
        QCOMPARE(labels.front().causingRevision, head.revision.id);
        QVERIFY(staleLabels(reopened.store(), drumTask).take().empty());
        std::string branchesAfter;
        const auto bsAfter = svc.branches().take();
        for (const auto& b : bsAfter) branchesAfter += b.name + (b.head ? b.head->str() : "") + ";";
        QCOMPARE(branchesAfter, branchesBefore);
    }

    void taskLabelsAreIdempotent() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        const auto s = subjects();
        Composition harm = song();
        harm.chords[9].symbol = "Am";
        const auto report = evaluateInvalidation(s, upstreamChange(env(song()), env(harm)));
        const auto rev = svc.snapshot("main").take().revision.id;
        auto n = recordStaleLabels(store, ws::processIdGenerator(), rev, report, kAt);
        QVERIFY(n.ok());
        QCOMPARE(n.value(), report.staleCount());
        QCOMPARE(recordStaleLabels(store, ws::processIdGenerator(), rev, report, kAt).value(), std::size_t(0));
        auto labels = staleLabels(store, s[1].task).take();
        QCOMPARE(labels.size(), std::size_t(1));
        QCOMPARE(labels.front().kind, InvalidationSubject::Kind::Task);
        QVERIFY(staleLabels(store, s[0].task).take().empty());   // retained
        QVERIFY(staleLabels(store, s[6].task).take().empty());   // final task: never labelled
        QVERIFY(!recordStaleLabels(store, ws::processIdGenerator(), ws::RevisionId{}, report, kAt).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_dependency_invalidation, DependencyInvalidationTest)
#include "test_dependency_invalidation.moc"
