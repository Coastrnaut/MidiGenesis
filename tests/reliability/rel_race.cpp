// MG-1092 US3 (R8F40-AC02): two accepts prepared against the same version, released together from two threads, on the
// thread-safe in-memory workspace store: through two WorkspaceService instances and through the single writer queue.
// Exactly one is stored, the other is refused ws.service.stale and stores nothing; the refused request comes back to
// its caller unchanged (nothing merged or dropped silently).
#include <array>
#include <latch>
#include <memory>
#include <thread>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/writer_queue.h"
#include "rel_support.h"

namespace mgrel {
namespace {

using namespace mg::ws;
constexpr int kRounds = 200;

ChangeRequest editRequest(const std::string& token, int content) {
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = token;
    r.proposed = envelopeFromScore(revisionSong(content)).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "reliability race";
    return r;
}

std::size_t historySize(WorkspaceService& s) {
    auto h = s.history("main", kMaxHistoryLimit);
    return h.ok() ? h.value().size() : 0;
}

struct Tally {
    int roundsOk = 0, stale = 0, busyRetries = 0, other = 0;
};

// Checks one round's two outcomes and the head; returns the winner index or -1.
int judge(int round, const std::array<mg::Result<CommitResult>, 2>& res, const std::array<ChangeRequest, 2>& req,
          const Snapshot& head, std::size_t before, std::size_t after, Tally& t) {
    const std::string r = "round " + std::to_string(round) + ": ";
    const int okCount = (res[0].ok() ? 1 : 0) + (res[1].ok() ? 1 : 0);
    expect(okCount == 1, r + "exactly one accept succeeds");
    if (okCount != 1) return -1;
    const int win = res[0].ok() ? 0 : 1, lose = 1 - win;
    const bool stale = res[lose].error().code == "ws.service.stale";
    expect(stale, r + "the other accept is refused ws.service.stale (got " + res[lose].error().code + ")");
    if (stale) ++t.stale; else ++t.other;
    expect(after == before + 1, r + "history grew by exactly one version");
    expect(mg::projectText(head.envelope.score) == mg::projectText(req[win].proposed.score), r + "the head is the winner's content");
    expect(head.token == res[win].value().token, r + "the head token is the winner's");
    ++t.roundsOk;
    return win;
}

void report(const Tally& t, const char* path) {
    note("path", path);
    count("rounds", kRounds);
    count("rounds_one_winner", t.roundsOk);
    count("refused_stale", t.stale);
    count("refused_other", t.other);
    count("busy_retries", t.busyRetries);
    expect(t.roundsOk == kRounds && t.stale == kRounds, std::string(path) + ": one winner and one stale refusal in every round");
}

}  // namespace

void raceService() {
    MemoryWorkspaceStore store;
    expect(WorkspaceService::create(store, "race").ok(), "workspace created");
    auto observer = WorkspaceService::open(store);
    expect(observer.ok(), "observer opened");
    if (!observer.ok()) return;
    Tally t;
    for (int round = 0; round < kRounds; ++round) {
        auto head = observer.value().snapshot("main");
        expect(head.ok(), "head readable");
        if (!head.ok()) return;
        const std::size_t before = historySize(observer.value());
        std::array<ChangeRequest, 2> req = {editRequest(head.value().token.str(), 1000 + 2 * round),
                                            editRequest(head.value().token.str(), 1001 + 2 * round)};
        // Odd rounds: the person against a non-person writer (system actor); even rounds: two person sessions.
        const std::array<Actor, 2> who = {Actor::user(), round % 2 ? Actor::system() : Actor::user()};
        std::array<mg::Result<CommitResult>, 2> res = {mg::Result<CommitResult>::fail("unset", ""), mg::Result<CommitResult>::fail("unset", "")};
        std::latch go(2);
        std::array<std::thread, 2> th;
        int retries[2] = {0, 0};
        for (int i = 0; i < 2; ++i)
            th[i] = std::thread([&, i] {
                auto svc = WorkspaceService::open(store);
                if (!svc.ok()) { res[i] = svc.error(); go.count_down(); return; }
                go.arrive_and_wait();
                for (int attempt = 0; attempt < 20; ++attempt) {
                    res[i] = svc.value().commit(req[i], who[i]);  // same base token on every retry
                    if (res[i].ok() || res[i].error().code != "ws.store.busy") break;
                    ++retries[i];
                }
            });
        for (auto& x : th) x.join();
        t.busyRetries += retries[0] + retries[1];
        auto after = observer.value().snapshot("main");
        expect(after.ok(), "head readable after the round");
        if (!after.ok()) return;
        const ChangeRequest copy = req[0];
        judge(round, res, req, after.value(), before, historySize(observer.value()), t);
        expect(copy.baseToken == req[0].baseToken && mg::projectText(copy.proposed.score) == mg::projectText(req[0].proposed.score), "requests unchanged by the race");
    }
    report(t, "service");
}

void raceQueue() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    expect(WorkspaceService::create(*mem, "race").ok(), "workspace created");
    auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
    expect(q.ok(), "writer queue started");
    if (!q.ok()) return;
    auto observer = WorkspaceService::open(*mem);
    expect(observer.ok(), "observer opened");
    if (!observer.ok()) return;
    WriterQueue& queue = *q.value();
    Tally t;
    for (int round = 0; round < kRounds; ++round) {
        auto head = queue.snapshot("main").get();
        expect(head.ok(), "head readable");
        if (!head.ok()) break;
        const std::size_t before = historySize(observer.value());
        std::array<ChangeRequest, 2> req = {editRequest(head.value().token.str(), 5000 + 2 * round),
                                            editRequest(head.value().token.str(), 5001 + 2 * round)};
        const std::array<Actor, 2> who = {Actor::user(), round % 2 ? Actor::system() : Actor::user()};
        std::array<mg::Result<CommitResult>, 2> res = {mg::Result<CommitResult>::fail("unset", ""), mg::Result<CommitResult>::fail("unset", "")};
        std::latch go(2);
        std::array<std::thread, 2> th;
        for (int i = 0; i < 2; ++i)
            th[i] = std::thread([&, i] {
                go.arrive_and_wait();
                res[i] = queue.commit(req[i], who[i]).get();  // the queue never retries or rebases
            });
        for (auto& x : th) x.join();
        auto after = queue.snapshot("main").get();
        expect(after.ok(), "head readable after the round");
        if (!after.ok()) break;
        judge(round, res, req, after.value(), before, historySize(observer.value()), t);
    }
    queue.stop();
    report(t, "writer_queue");
}

}  // namespace mgrel
