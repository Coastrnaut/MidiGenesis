// MG-356: child process for the persistence end-to-end matrix (tests/workspace_qt/test_workspace_persistence_e2e.cpp).
// Usage: workspace_e2e_child <db> <stage> [close|kill]
// Runs the song's life up to <stage> on a new workspace file, each step acknowledged by a committed write:
//   brief       a session with the musician's brief (blob kind brief) is committed
//   intent      + a role task and its request intent (prompt digest, budget reservation) committed before any request
//   dispatched  + the dispatch mark and one stand-in request appended to <db>.requests.log (the only "network" here)
//   receipt     + the validated response committed as candidate and pending proposal
//   candidate   + a role patch stored as a role candidate (not yet decided)
//   approved    + the musician approves that candidate (new version on main)
//   undone      + the musician undoes the approval (new version equal to the previous one)
//   edited      + a manual edit after the undo
// It then computes the persistence fingerprint, prints "READY <stage> <json>" (flushed) and blocks until the parent kills
// it with TerminateProcess: no destructor, close or flush runs. Offline; test-time only.
// MG-2462: with a third argument the song is opened as the studio opens it (a checkpoint at the start), and a line
// "NOTES <json>" with the acknowledged notes comes before READY. "kill" then waits to be killed as above; "close" ends with
// the studio's normal close and exit code 0, or 1 when that close was not clean.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/shutdown.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "persistence_fingerprint.h"

using namespace mg::ws;

namespace {

constexpr mg::Tick kBar = 1920;

mg::Composition song(int pitchOffset) {
    mg::Composition c;
    c.title = "Persistence";
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int b = 0; b < 4; ++b) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 60 + pitchOffset + b;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// [track id, start, duration, pitch, velocity, note id, locked] of every note, in the song's own order.
mg::Json noteRows(const mg::Composition& c) {
    mg::Json rows = mg::Json::array();
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            rows.push(mg::Json(mg::JsonArray{mg::Json(static_cast<std::int64_t>(t.id)), mg::Json(static_cast<std::int64_t>(n.start)),
                                             mg::Json(static_cast<std::int64_t>(n.duration)), mg::Json(n.pitch), mg::Json(n.velocity),
                                             mg::Json(static_cast<std::int64_t>(n.id)), mg::Json(n.locked)}));
    return rows;
}

int fail(const mg::Error& e) {
    std::fprintf(stderr, "workspace_e2e_child: %s: %s\n", e.code.c_str(), e.message.c_str());
    return 1;
}

const std::vector<std::string> kStages = {"brief", "intent", "dispatched", "receipt", "candidate", "approved", "undone", "edited"};

}  // namespace

MG_TEST_MAIN_ARGS(workspace_e2e_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string ending = argc == 4 ? argv[3] : "";
    if ((argc != 3 && argc != 4) || (argc == 4 && ending != "close" && ending != "kill")) {
        std::fprintf(stderr, "usage: workspace_e2e_child <db> <stage> [close|kill]\n");
        return 2;
    }
    const std::string db = argv[1], stage = argv[2];
    std::size_t last = kStages.size();
    for (std::size_t i = 0; i < kStages.size(); ++i)
        if (kStages[i] == stage) last = i;
    if (last == kStages.size()) {
        std::fprintf(stderr, "workspace_e2e_child: unknown stage %s\n", stage.c_str());
        return 2;
    }
    const auto reached = [&](const char* s) {
        for (std::size_t i = 0; i <= last; ++i)
            if (kStages[i] == s) return true;
        return false;
    };
    auto store = SqliteWorkspaceStore::open(db);
    if (!store.ok()) return fail(store.error());
    auto svc = WorkspaceService::create(*store.value(), "Persistence matrix");
    if (!svc.ok()) return fail(svc.error());
    auto person = DocumentBridge::attach(svc.value());
    if (!person.ok()) return fail(person.error());
    SaveTracker tracker;
    std::optional<CheckpointScheduler> checkpoints;
    if (!ending.empty()) {
        auto c = CheckpointScheduler::create(svc.value(), "main", &tracker, {}, 0);
        if (!c.ok()) return fail(c.error());
        checkpoints.emplace(std::move(c).take());
        if (auto r = checkpoints->stage(0); !r.ok()) return fail(r.error());
    }
    if (auto e = person->edit(song(0), "seed"); !e.ok()) return fail(e.error());
    IdGenerator& ids = processIdGenerator();
    const UtcTime t = utcNow();
    auto head = svc->snapshot("main");
    if (!head.ok()) return fail(head.error());
    // brief
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Collaborative, std::nullopt, "{}",
                             SessionStatus::Active, t, t};
    // With an ending the program's own session service stores the session and its tasks, so that the normal close can read them.
    mg::orch::SessionService sessions(*store.value());
    std::optional<TaskRecord> planned;
    if (!ending.empty()) {
        mg::orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        cfg.brief = "A calm piano verse in D minor; keep the melody singable.";
        auto made = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 4}}).value(), mg::orch::TaskActor::user());
        if (!made.ok()) return fail(made.error());
        planned = made->task("form@song")->record;
    } else {
        auto tx = store.value()->write();
        if (!tx.ok()) return fail(tx.error());
        auto brief = tx.value()->writeBlobs().put(BlobKind::Brief, "A calm piano verse in D minor; keep the melody singable.");
        if (!brief.ok()) return fail(brief.error());
        s.briefHash = brief->ref.hash;
        if (auto r = tx.value()->insertSession(s); !r.ok()) return fail(r.error());
        if (auto r = tx.value()->commit(); !r.ok()) return fail(r.error());
    }
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "melody", "bars 1-4", head->revision.id, "[]", "[]", "local-qwen", 9, 1,
                    TaskStatus::Running, "", t, t};
    RequestJournal journal(*store.value());
    std::optional<AttemptId> attempt;
    if (reached("intent")) {
        if (planned) {
            using mg::orch::TaskState;
            const auto system = mg::orch::TaskActor::systemActor();
            if (auto r = sessions.transition(planned->id, TaskState::Queued, 0, TaskState::Ready, system, ""); !r.ok()) return fail(r.error());
            if (auto r = sessions.transition(planned->id, TaskState::Ready, 1, TaskState::Running, system, ""); !r.ok()) return fail(r.error());
            task = *planned;
        } else {
            auto tx = store.value()->write();
            if (!tx.ok()) return fail(tx.error());
            if (auto r = tx.value()->insertTask(task); !r.ok()) return fail(r.error());
            if (auto r = tx.value()->commit(); !r.ok()) return fail(r.error());
        }
        IntentInput ii;
        ii.task = task.id;
        ii.reserveMicros = 2500;
        ii.requestDigest = std::string(64, 'c');
        auto intent = journal.recordIntent(ii);
        if (!intent.ok()) return fail(intent.error());
        attempt = intent->attempt;
    }
    if (reached("dispatched")) {
        auto sent = journal.dispatch(*attempt, [&](const DispatchPermit& p) {
            std::ofstream log(db + ".requests.log", std::ios::app);  // stand-in for a provider request
            log << p.attempt().str() << "\n";
            log.close();
            return log ? mg::okStatus() : mg::Status::fail("test.log", "request log not written");
        });
        if (!sent.ok()) return fail(sent.error());
    }
    if (reached("receipt")) {
        ReceiptInput in;
        in.attempt = *attempt;
        in.proposed = envelopeFromScore(song(5)).value();
        in.provenance = "{\"model\":\"test-native\",\"profile\":\"local-qwen\",\"role\":\"melody\",\"seed\":9}";
        in.usage = Usage{};
        auto r = journal.recordReceipt(in);
        if (!r.ok()) return fail(r.error());
    }
    std::optional<mg::orch::StoredCandidate> stored;
    if (reached("candidate")) {
        auto base = svc->snapshot("main");
        if (!base.ok()) return fail(base.error());
        mg::orch::NotePatch p;
        p.add = {mg::orch::NoteAdd{"Lead", 67, kBar + 960, 240, 90}};
        const auto ingest = mg::orch::checkNotePatch(base->envelope.score, mg::orch::IngestScope::bars("melody", 2, 2, {"Lead"}), p);
        if (ingest.outcome != mg::orch::IngestOutcome::Accepted) return fail(mg::Error{"test.ingest", "patch not accepted"});
        auto c = mg::orch::storeIngestedCandidate(svc.value(), ids, task.id,
                                                  mg::orch::CandidateProvenance{"melody", "pp_0123456789abcdef", "offline-test", true},
                                                  base.value(), ingest, t);
        if (!c.ok()) return fail(c.error());
        stored = c.value();
    }
    if (reached("approved")) {
        if (auto r = person->refresh(); !r.ok()) return fail(r.error());
        auto a = mg::orch::approveCandidate(person.value(), stored->record, "approve melody");
        if (!a.ok()) return fail(a.error());
    }
    if (reached("undone")) {
        auto u = person->undo();
        if (!u.ok()) return fail(u.error());
    }
    if (reached("edited")) {
        auto e = person->edit(song(2), "manual edit");
        if (!e.ok()) return fail(e.error());
    }
    auto fp = mg::test::persistenceFingerprint(*store.value());
    if (!fp.ok()) return fail(fp.error());
    if (!ending.empty()) std::printf("NOTES %s\n", noteRows(person->score()).dump().c_str());
    std::printf("READY %s %s\n", stage.c_str(), fp.value().dump().c_str());
    std::fflush(stdout);
    if (ending == "close") {
        ShutdownInputs in;
        in.service = &svc.value();
        in.checkpoints = &*checkpoints;
        const ShutdownReport closed = gracefulShutdown(in, 1000);
        if (!closed.clean) std::fprintf(stderr, "workspace_e2e_child: %s\n", describeShutdown(closed).c_str());
        return closed.clean ? 0 : 1;
    }
    std::string line;
    for (;;) std::getline(std::cin, line);  // blocks until killed (the parent never writes)
}
