// MG-339 (extended by MG-340/MG-341): child process for the crash tests (tests/workspace_qt/test_workspace_crash.cpp).
// Usage: workspace_crash_child <db> <scenario>
// Builds a workspace on <db> (session, task, one attempt), runs the scenario up to an exact point, prints one line
// "READY <scenario> <json>" (flushed) and then blocks reading standard input. The parent kills it with QProcess::kill
// (TerminateProcess on Windows): no further code of this process runs - no destructors, no store close, no flush.
// Scenarios:
//   receipt-before-commit  the response is validated and encoded in memory; nothing about it is committed
//   receipt-after-commit   RequestJournal::recordReceipt returned success (receipt committed)
//   intent-committed       (MG-340) recordIntent committed; nothing dispatched or sent
//   dispatch-marked        (MG-340) the dispatch mark committed; the stand-in request was not sent yet
//   after-send             (MG-340) the stand-in sender appended one line to <db>.requests.log (flushed and closed)
//   correction-before-link (MG-4981) inside the last transaction of a correction: the corrected candidate is written, its
//                          link to the original is not, nothing of the transaction is committed
//   correction-stored      (MG-4981) storing the correction returned success
// Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <string>

#include "correction_song_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Crash";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int fail(const mg::Error& e) {
    std::fprintf(stderr, "workspace_crash_child: %s: %s\n", e.code.c_str(), e.message.c_str());
    return 1;
}

[[noreturn]] void readyAndWait(const std::string& scenario, const mg::Json& j) {
    std::printf("READY %s %s\n", scenario.c_str(), j.dump().c_str());
    std::fflush(stdout);
    std::string line;
    for (;;) std::getline(std::cin, line);  // blocks until killed (the parent never writes)
}

// MG-4981: forwards to the song's store on disk, counts the write transactions and keeps the open one to look into it.
class CountingStore final : public WorkspaceStore {
public:
    explicit CountingStore(WorkspaceStore& song) : song_(song) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return song_.read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override {
        auto tx = song_.write();
        if (tx.ok()) ++writes, open = tx.value().get();
        return tx;
    }
    bool readOnly() const override { return song_.readOnly(); }

    int writes = 0;
    StoreTransaction* open = nullptr;  // the newest one; used only while it is open

private:
    WorkspaceStore& song_;
};

// MG-4981: stores a correction. A correction has three writes: the request, the version, and the candidate with its link. In the
// third one the only identifier drawn is that of the link, after the candidate is written. There `before` stops the program.
int correction(WorkspaceStore& disk, const std::string& scenario) {
    auto made = WorkspaceService::create(disk, "Correction");
    if (!made.ok()) return fail(made.error());
    auto original = mgtest::correctionSong(disk, made.value());
    if (!original.ok()) return fail(original.error());
    mg::Json out = mg::Json::object();
    out["task"] = original.value().record.task.str();
    out["original"] = original.value().recordHash;
    CountingStore store(disk);
    auto song = WorkspaceService::open(store);
    if (!song.ok()) return fail(song.error());
    store.writes = 0;
    IdGenerator ids(
        [&]() -> std::int64_t {
            if (scenario == "correction-before-link" && store.writes >= 3) {
                const auto newest = store.open->events(1);  // what this transaction sees
                out["newest"] = newest.ok() && !newest.value().empty() ? newest.value()[0].kind : std::string();
                readyAndWait(scenario, out);
            }
            return utcNow().ms;
        },
        [](std::uint8_t* bytes, std::size_t n) {
            std::random_device random;
            for (std::size_t i = 0; i < n; ++i) bytes[i] = static_cast<std::uint8_t>(random());
            return true;
        });
    auto child = mgtest::correctOriginal(song.value(), ids, original.value().recordHash);
    if (!child.ok()) return fail(child.error());
    if (scenario != "correction-stored") {
        std::fprintf(stderr, "workspace_crash_child: %s: the point was not reached (%d writes)\n", scenario.c_str(), store.writes);
        return 1;
    }
    out["child"] = child.value().stored.recordHash;
    out["writes"] = store.writes;
    readyAndWait(scenario, out);
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_crash_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "usage: workspace_crash_child <db> <scenario>\n");
        return 2;
    }
    const std::string db = argv[1], scenario = argv[2];
    auto store = SqliteWorkspaceStore::open(db);
    if (!store.ok()) return fail(store.error());
    if (scenario == "correction-before-link" || scenario == "correction-stored") return correction(*store.value(), scenario);
    auto svc = WorkspaceService::create(*store.value(), "Crash test");
    if (!svc.ok()) return fail(svc.error());
    auto head = svc->snapshot("main");
    if (!head.ok()) return fail(head.error());
    IdGenerator& ids = processIdGenerator();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Collaborative, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "melody", "bars 1-4", head->revision.id, "[]", "[]", "local-qwen", 9, 1,
                    TaskStatus::Running, "", t, t};
    AttemptRecord attempt{ids.next<IdKind::Attempt>().value(), task.id, DispatchState::Dispatched, 0, {}, std::nullopt, t, t};
    {
        auto tx = store.value()->write();
        if (!tx.ok()) return fail(tx.error());
        for (const auto& r : {tx.value()->insertSession(s), tx.value()->insertTask(task), tx.value()->insertAttempt(attempt)})
            if (!r.ok()) return fail(r.error());
        if (auto r = tx.value()->commit(); !r.ok()) return fail(r.error());
    }
    RequestJournal journal(*store.value());
    if (scenario == "intent-committed" || scenario == "dispatch-marked" || scenario == "after-send") {
        IntentInput ii;
        ii.task = task.id;
        ii.reserveMicros = 2500;
        ii.requestDigest = std::string(64, 'c');
        auto intent = journal.recordIntent(ii);
        if (!intent.ok()) return fail(intent.error());
        mg::Json j = mg::Json::object();
        j["attempt"] = intent->attempt.str();
        j["session"] = s.id.str();
        if (scenario == "dispatch-marked") {
            auto permit = journal.beginDispatch(intent->attempt);
            if (!permit.ok()) return fail(permit.error());
        }
        if (scenario == "after-send") {
            auto sent = journal.dispatch(intent->attempt, [&](const DispatchPermit& p) {
                std::ofstream log(db + ".requests.log", std::ios::app);  // stand-in for a provider request
                log << p.attempt().str() << "\n";
                log.close();
                return log ? mg::okStatus() : mg::Status::fail("test.log", "request log not written");
            });
            if (!sent.ok()) return fail(sent.error());
        }
        auto usage = journal.budgetUsage(s.id);
        if (!usage.ok()) return fail(usage.error());
        j["counted"] = usage->countedMicros;
        readyAndWait(scenario, j);
    }
    ReceiptInput in;
    in.attempt = attempt.id;
    in.proposed = envelopeFromScore(score(5)).value();
    in.provenance = "{\"model\":\"test-native\",\"profile\":\"local-qwen\",\"role\":\"melody\",\"seed\":9}";
    in.usage = Usage{};  // unknown
    mg::Json out = mg::Json::object();
    out["attempt"] = attempt.id.str();
    out["task"] = task.id.str();
    out["envelopeHash"] = envelopeHash(in.proposed);
    if (scenario == "receipt-before-commit") {
        auto enc = encodeEnvelope(in.proposed);  // validated and encoded in memory only
        if (!enc.ok()) return fail(enc.error());
        readyAndWait(scenario, out);
    }
    if (scenario == "receipt-after-commit") {
        auto r = journal.recordReceipt(in);
        if (!r.ok()) return fail(r.error());
        out["candidate"] = r->candidate.str();
        out["proposal"] = r->proposal.str();
        out["candidateHash"] = r->candidateHash;
        readyAndWait(scenario, out);
    }
    std::fprintf(stderr, "workspace_crash_child: unknown scenario %s\n", scenario.c_str());
    return 2;
}
