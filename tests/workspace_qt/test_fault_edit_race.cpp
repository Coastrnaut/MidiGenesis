// MG-565: concurrent edit race on a real SQLite song file. A person (manual edits prepared against the version they see,
// and undo) and an assistant (stages a candidate on a snapshot, then the person approves it) act at the same time
// through the single writer queue (MG-324). Approval goes through MG-363 orch::approveCandidate against the candidate's base
// token; a stale approval is refused and the candidate is checked by MG-365 orch::rebaseCandidate: re-validated and stored on
// the current version when nothing collides (then approved), or staged as a conflict (never applied).
// Schedules: (1) every interleaving of the person's and the assistant's steps, deterministic, each on a fresh copy of
// the song, with the person's bass edit either disjoint from or colliding with the candidate's note; (2) real threads
// submitting with seeded random delays (seeds printed). After each run an independent read-only connection checks the
// whole history: every version was committed on its parent (no stale write), every approval equals its parent plus
// exactly the candidate's change, every manual edit changes only the note it meant to change, undo equals its target, no
// approval applies a note the person changed after the candidate's base, and the number of versions equals the number of
// successful commits.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/writer_queue.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::ws;


namespace {

constexpr int kAgentBar = 3;    // the candidate changes the bass note of bar 4 (index 3)
constexpr int kAgentPitch = 47;

Composition seedSong() {
    Composition c;
    c.title = "Race";
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * 1920;
            n.duration = 960;
            n.pitch = std::string(name) == "Lead" ? 72 : 40;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
std::string canon(const Composition& c) { return mg::toJson(c).dump(); }

struct NoteRef {
    int track = 0, bar = 0;
    bool operator<(const NoteRef& o) const { return std::tie(track, bar) < std::tie(o.track, o.bar); }
    bool operator==(const NoteRef&) const = default;
};
// Notes whose pitch differs between two scores of the same layout.
std::set<NoteRef> changed(const Composition& a, const Composition& b) {
    std::set<NoteRef> out;
    for (int t = 0; t < 2; ++t)
        for (int i = 0; i < 8; ++i)
            if (a.tracks[t].notes[i].pitch != b.tracks[t].notes[i].pitch || a.tracks[t].notes[i].id != b.tracks[t].notes[i].id) out.insert({t, i});
    if (a.tracks.size() != b.tracks.size()) out.insert({-1, -1});
    return out;
}

enum class Step { Observe, EditLead, EditBass, Undo, Stage, Approve };
const char* stepName(Step s) {
    switch (s) {
        case Step::Observe: return "observe";
        case Step::EditLead: return "edit_lead";
        case Step::EditBass: return "edit_bass";
        case Step::Undo: return "undo";
        case Step::Stage: return "stage";
        case Step::Approve: return "approve";
    }
    return "?";
}

// Shared state of one run (accessed only from writer-queue jobs, which run one at a time).
struct Run {
    std::optional<ws::Snapshot> observed;  // what the person sees
    std::optional<orch::StoredCandidate> candidate;
    TaskId task;
    int bassBar = 0;  // the bar the person's bass edit changes
    int commits = 0, staleRefusals = 0, rebased = 0, conflicts = 0, approvals = 0, approvalsRefused = 0;
    std::vector<std::string> log;
    IdGenerator ids;
};

orch::ReadSet bassReads() { return orch::defaultReadSet("bass", orch::ReadRegion::bars(1, 8)); }
orch::IngestScope bassScope() { return orch::IngestScope::bars("bass_specialist", 1, 8, {"Bass"}); }

Status runStep(WorkspaceService& svc, Run& run, Step step) {
    auto bridge = DocumentBridge::attach(svc);
    if (!bridge.ok()) return Status(bridge.error());
    const UtcTime at{1767225600000};
    switch (step) {
        case Step::Observe: {
            run.observed = bridge.value().head();
            run.log.push_back("observe@" + std::to_string(bridge.value().head().revision.sequence));
            return okStatus();
        }
        case Step::EditLead:
        case Step::EditBass: {
            if (!run.observed) run.observed = bridge.value().head();
            Composition edited = run.observed->envelope.score;
            if (step == Step::EditLead) edited.tracks[0].notes[2].pitch += 1;
            else edited.tracks[1].notes[run.bassBar].pitch += 2;
            auto env = envelopeWithScore(run.observed->envelope, edited, "manual edit");
            if (!env.ok()) return Status(env.error());
            auto r = bridge.value().commitEnvelope(env.value(), ws::ChangeKind::ManualEdit, run.observed->token.str(), stepName(step));
            if (r.ok()) {
                ++run.commits;
                run.log.push_back(std::string(stepName(step)) + " committed");
            } else if (r.error().code == "ws.service.stale") {
                ++run.staleRefusals;
                run.log.push_back(std::string(stepName(step)) + " stale");
            } else {
                return Status(r.error());
            }
            run.observed.reset();  // the person's view refreshes after a gesture
            return okStatus();
        }
        case Step::Undo: {
            if (!bridge.value().canUndo()) {
                run.log.push_back("undo empty");
                return okStatus();
            }
            auto r = bridge.value().undo();
            if (!r.ok()) return Status(r.error());
            ++run.commits;
            run.log.push_back("undo committed");
            run.observed.reset();
            return okStatus();
        }
        case Step::Stage: {
            const ws::Snapshot head = bridge.value().head();
            orch::NotePatch p;
            p.modify = {orch::NoteModify{head.envelope.score.tracks[1].notes[kAgentBar].id, kAgentPitch, std::nullopt, std::nullopt, std::nullopt}};
            auto stored = orch::storeIngestedCandidate(svc, run.ids, run.task, orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, head,
                                                 orch::checkNotePatch(head.envelope.score, bassScope(), p), at);
            if (!stored.ok()) return Status(stored.error());
            run.candidate = stored.value();
            run.log.push_back("stage@" + std::to_string(head.revision.sequence));
            return okStatus();
        }
        case Step::Approve: {
            if (!run.candidate) {
                run.log.push_back("approve nothing");
                return okStatus();
            }
            auto r = orch::approveCandidate(bridge.value(), run.candidate->record, "approve");
            if (r.ok()) {
                ++run.commits;
                ++run.approvals;
                run.log.push_back("approve committed");
                return okStatus();
            }
            if (r.error().code != "ws.service.stale") return Status(r.error());
            ++run.approvalsRefused;
            auto head = svc.snapshot("main");
            if (!head.ok()) return Status(head.error());
            auto rb = orch::rebaseCandidate(svc, run.ids, run.task, bassReads(), bassScope(), *run.candidate, head.value(), at);
            if (!rb.ok()) return Status(rb.error());
            if (rb.value().kind == orch::RebaseKind::Conflict) {
                ++run.conflicts;
                run.log.push_back("approve stale -> conflict staged");
                return okStatus();
            }
            ++run.rebased;
            (void)bridge.value().refresh();
            auto again = orch::approveCandidate(bridge.value(), rb.value().rebased->record, "approve rebased");
            if (!again.ok()) return Status(again.error());
            ++run.commits;
            ++run.approvals;
            run.log.push_back("approve stale -> rebased and approved");
            return okStatus();
        }
    }
    return okStatus();
}

std::string prepare(QTemporaryDir& dir) {
    const std::string db = dir.filePath(QStringLiteral("template.sqlite")).toStdString();
    auto store = SqliteWorkspaceStore::open(db);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::create(*store.value(), "race");
    if (!svc.ok()) return {};
    auto b = DocumentBridge::attach(svc.value());
    if (!b.ok() || !b->edit(seedSong(), "seed").ok()) return {};
    return db;
}

StoreFactory factoryFor(const std::string& db) {
    return [db]() -> Result<std::shared_ptr<WorkspaceStore>> {
        auto s = SqliteWorkspaceStore::open(db);
        if (!s.ok()) return Result<std::shared_ptr<WorkspaceStore>>(s.error());
        return std::shared_ptr<WorkspaceStore>(std::move(s).take());
    };
}

// The independent history oracle. Returns an empty string when every rule holds.
std::string checkHistory(const std::string& db, const Run& run, std::size_t initialVersions) {
    SqliteOptions o;
    o.readOnly = true;
    auto store = SqliteWorkspaceStore::open(db, o);
    if (!store.ok()) return "oracle open: " + store.error().code;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return "oracle service";
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (!h.ok()) return "history";
    std::vector<RevisionSummary> versions(h.value().rbegin(), h.value().rend());  // oldest first
    if (versions.size() != initialVersions + static_cast<std::size_t>(run.commits))
        return "versions " + std::to_string(versions.size()) + " != " + std::to_string(initialVersions + run.commits);
    const std::string candidateBase = run.candidate ? run.candidate->record.baseRevision.str() : "";
    std::optional<int> baseBass;
    if (!candidateBase.empty()) {
        auto b = svc.value().snapshotAt(candidateBase);
        if (b.ok()) baseBass = b.value().envelope.score.tracks[1].notes[kAgentBar].pitch;
    }
    std::string trail;
    for (std::size_t i = 1; i < versions.size(); ++i) {
        const auto& v = versions[i];
        const auto& p = versions[i - 1];
        auto md = svc.value().revisionMetadata(v.record.id.str());
        if (!md.ok()) return "metadata";
        if (!md.value().baseRevision || md.value().baseRevision->str() != p.record.id.str())
            return "version " + std::to_string(i) + " not committed on its parent";
        if (i < initialVersions) continue;  // the empty first version and the seed belong to the fixture
        const Composition cur = svc.value().snapshotAt(v.record.id.str()).value().envelope.score;
        const Composition par = svc.value().snapshotAt(p.record.id.str()).value().envelope.score;
        const auto diff = changed(par, cur);
        const std::string op = md.value().operation;
        trail += op + "[";
        for (const auto& d : diff) trail += std::to_string(d.track) + ":" + std::to_string(d.bar) + " ";
        trail += "] ";
        if (op == "approval") {
            if (diff != std::set<NoteRef>{{1, kAgentBar}} || cur.tracks[1].notes[kAgentBar].pitch != kAgentPitch)
                return "approval " + std::to_string(i) + " is not parent + candidate change";
            // FR-003 (net change): the note the suggestion changes must still hold its value from the suggestion's base.
            if (baseBass && par.tracks[1].notes[kAgentBar].pitch != *baseBass)
                return "approval applied over the person's later change of the same note: " + trail;
        } else if (op == "manual_edit") {
            if (diff.size() != 1) return "manual edit " + std::to_string(i) + " changed " + std::to_string(diff.size()) + " notes";
        } else if (op == "undo") {
            if (!md.value().target) return "undo without target";
            const Composition target = svc.value().snapshotAt(md.value().target->str()).value().envelope.score;
            if (canon(target) != canon(cur)) return "undo " + std::to_string(i) + " differs from its target";
        } else {
            return "unexpected operation " + op;
        }
    }
    auto problems = store.value()->integrityProblems();
    if (!problems.ok() || !problems.value().empty()) return "integrity";
    return {};
}

// All interleavings of two step sequences (order within each preserved).
void interleavings(const std::vector<Step>& a, const std::vector<Step>& b, std::vector<Step>& cur, std::size_t i, std::size_t j,
                   std::vector<std::vector<std::pair<int, Step>>>& out, std::vector<std::pair<int, Step>>& tagged) {
    if (i == a.size() && j == b.size()) {
        out.push_back(tagged);
        return;
    }
    if (i < a.size()) {
        tagged.push_back({0, a[i]});
        interleavings(a, b, cur, i + 1, j, out, tagged);
        tagged.pop_back();
    }
    if (j < b.size()) {
        tagged.push_back({1, b[j]});
        interleavings(a, b, cur, i, j + 1, out, tagged);
        tagged.pop_back();
    }
}

std::size_t versionsOf(const std::string& db) {
    SqliteOptions o;
    o.readOnly = true;
    auto store = SqliteWorkspaceStore::open(db, o);
    auto svc = WorkspaceService::open(*store.value());
    return svc.value().history("main", kMaxHistoryLimit).value().size();
}

}  // namespace

class TestFaultEditRace : public QObject {
    Q_OBJECT
private slots:
    void everyInterleaving();
    void randomizedThreads();
    void approveWithoutCandidate();
};

// Edge case: an approval before anything was staged stores nothing.
void TestFaultEditRace::approveWithoutCandidate() {
    QTemporaryDir dir;
    const std::string db = prepare(dir);
    QVERIFY(!db.empty());
    const std::size_t initial = versionsOf(db);
    auto queue = WriterQueue::start(factoryFor(db));
    QVERIFY(queue.ok());
    Run run;
    run.task = run.ids.next<IdKind::Task>().take();
    for (Step step : {Step::Approve, Step::Observe, Step::EditLead, Step::Approve}) {
        auto r = queue.value()->submit<bool>([&run, step](WorkspaceService& svc) -> Result<bool> {
                                 auto st = runStep(svc, run, step);
                                 if (!st.ok()) return Result<bool>(st.error());
                                 return true;
                             }).get();
        QVERIFY(r.ok());
    }
    queue.value()->stop();
    queue.value().reset();
    QCOMPARE(run.approvals, 0);
    QCOMPARE(run.commits, 1);
    const std::string err = checkHistory(db, run, initial);
    QVERIFY2(err.empty(), err.c_str());
    QCOMPARE(versionsOf(db), initial + 1);
}

void TestFaultEditRace::everyInterleaving() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir);
    QVERIFY(!templ.empty());
    const std::size_t initial = versionsOf(templ);
    const std::vector<Step> person{Step::Observe, Step::EditLead, Step::Observe, Step::EditBass, Step::Undo};
    const std::vector<Step> agent{Step::Stage, Step::Approve};
    std::vector<std::vector<std::pair<int, Step>>> schedules;
    std::vector<Step> cur;
    std::vector<std::pair<int, Step>> tagged;
    interleavings(person, agent, cur, 0, 0, schedules, tagged);
    QCOMPARE(schedules.size(), std::size_t(21));
    int runs = 0, stale = 0, rebased = 0, conflicts = 0, approvals = 0;
    for (int collide = 0; collide < 2; ++collide) {
        for (const auto& schedule : schedules) {
            const QString name = QStringLiteral("s%1.sqlite").arg(runs++);
            const QString path = dir.filePath(name);
            QVERIFY(QFile::copy(QString::fromStdString(templ), path));
            const std::string db = path.toStdString();
            auto queue = WriterQueue::start(factoryFor(db));
            QVERIFY(queue.ok());
            Run run;
            run.task = run.ids.next<IdKind::Task>().take();
            run.bassBar = collide ? kAgentBar : 6;
            std::string order;
            for (const auto& [who, step] : schedule) {
                order += std::string(who ? "A:" : "P:") + stepName(step) + " ";
                auto f = queue.value()->submit<bool>([&run, step = step](WorkspaceService& svc) -> Result<bool> {
                    auto s = runStep(svc, run, step);
                    if (!s.ok()) return Result<bool>(s.error());
                    return true;
                });
                auto r = f.get();
                QVERIFY2(r.ok(), qPrintable(QString::fromStdString(order + " -> " + (r.ok() ? "" : r.error().code))));
            }
            queue.value()->stop();
            queue.value().reset();
            const std::string err = checkHistory(db, run, initial);
            QVERIFY2(err.empty(), qPrintable(QString::fromStdString(order + ": " + err)));
            stale += run.staleRefusals + run.approvalsRefused;
            rebased += run.rebased;
            conflicts += run.conflicts;
            approvals += run.approvals;
            QFile::remove(path);
        }
    }
    QVERIFY(rebased > 0);
    QVERIFY(conflicts > 0);
    qInfo("MG-565 deterministic: %d schedules (21 interleavings x disjoint/colliding bass edit): %d stale refusals, %d disjoint "
          "rebases re-validated and approved, %d conflicts staged (never applied), %d approvals; every history rule held",
          runs, stale, rebased, conflicts, approvals);
}

void TestFaultEditRace::randomizedThreads() {
    QTemporaryDir dir;
    const std::string templ = prepare(dir);
    QVERIFY(!templ.empty());
    const std::size_t initial = versionsOf(templ);
    const unsigned baseSeed = 565000u;
    const int runsCount = 40;
    int stale = 0, rebased = 0, conflicts = 0, approvals = 0;
    for (int k = 0; k < runsCount; ++k) {
        const unsigned seed = baseSeed + static_cast<unsigned>(k);
        const QString path = dir.filePath(QStringLiteral("r%1.sqlite").arg(k));
        QVERIFY(QFile::copy(QString::fromStdString(templ), path));
        const std::string db = path.toStdString();
        auto queue = WriterQueue::start(factoryFor(db));
        QVERIFY(queue.ok());
        Run run;
        run.task = run.ids.next<IdKind::Task>().take();
        run.bassBar = (seed % 2) ? kAgentBar : 5;
        std::atomic<bool> failed{false};
        std::mutex errMutex;
        std::string firstError;
        auto actor = [&](std::vector<Step> steps, unsigned s) {
            std::mt19937 rng(s);
            std::uniform_int_distribution<int> delay(0, 3000);
            for (Step step : steps) {
                std::this_thread::sleep_for(std::chrono::microseconds(delay(rng)));
                auto r = queue.value()->submit<bool>([&run, step](WorkspaceService& svc) -> Result<bool> {
                                         auto st = runStep(svc, run, step);
                                         if (!st.ok()) return Result<bool>(st.error());
                                         return true;
                                     }).get();
                if (!r.ok()) {
                    failed = true;
                    std::lock_guard g(errMutex);
                    if (firstError.empty()) firstError = r.error().code + " " + r.error().message;
                }
            }
        };
        std::thread person(actor, std::vector<Step>{Step::Observe, Step::EditLead, Step::Observe, Step::EditBass, Step::Undo, Step::Observe,
                                                    Step::EditBass},
                           seed * 2u + 1u);
        std::thread agent(actor, std::vector<Step>{Step::Stage, Step::Approve}, seed * 2u + 2u);
        person.join();
        agent.join();
        queue.value()->stop();
        queue.value().reset();
        QVERIFY2(!failed, qPrintable(QStringLiteral("seed %1: %2").arg(seed).arg(QString::fromStdString(firstError))));
        const std::string err = checkHistory(db, run, initial);
        std::string log;
        for (const auto& l : run.log) log += l + "; ";
        QVERIFY2(err.empty(), qPrintable(QStringLiteral("seed %1: %2 [%3]").arg(seed).arg(QString::fromStdString(err), QString::fromStdString(log))));
        stale += run.staleRefusals + run.approvalsRefused;
        rebased += run.rebased;
        conflicts += run.conflicts;
        approvals += run.approvals;
        QFile::remove(path);
    }
    qInfo("MG-565 randomized: %d runs with real threads, seeds %u..%u: %d stale refusals, %d rebases approved, %d conflicts "
          "staged, %d approvals; every history rule held",
          runsCount, baseSeed, baseSeed + runsCount - 1, stale, rebased, conflicts, approvals);
}

MG_QTEST_GUILESS_MAIN(test_fault_edit_race, TestFaultEditRace)
#include "test_fault_edit_race.moc"
