// MG-5402 (Qt-free): the writes of a close share one waiting time while another program holds the song.
// The song is held by a stand-in store with a clock that the test sets: a write that is allowed to wait N ms moves the clock by
// N, or to the moment the song is let go. No case depends on the speed of the machine.
//   sharedWait          a waiting edit and three sessions with running steps, held: 5000 ms, then 250 ms for each later write,
//                       and every write is tried
//   shortWaitsEnd       six sessions: the short waits end after 1000 ms together, so the close waits 6000 ms at most; the same
//                       when every wait ends 40 ms late: no later write gets less for it
//   shortForeignWrite   let go after 4900 ms, then held for 200 ms by a short write: the next write still gets the song
//   usualWaitOutside    without a shared wait each write has its own 5000 ms, also after the block that shared it
//   shortHold           let go after 2 s: everything is stored and the close is normal
//   freeBetweenWrites   let go after the first write gave up: the later ones are stored; after renew() the edit too
//   nothingToRecord     sessions without a running step are not written, so only the close record is tried
//   memoryStore         the in-memory store waits as told
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/shutdown.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::orch::SessionService;
using mg::orch::TaskActor;
using mg::orch::TaskState;

// Another program holds the song until `freeAt`.
class HeldStore final : public WorkspaceStore {
public:
    std::int64_t clock = 0, freeAt = 0;
    int late = 0;              // a wait in vain ends so much later than allowed
    std::vector<int> allowed;  // of every write
    int failed = 0;
    MemoryWorkspaceStore inner;
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner.read(); }
    bool readOnly() const override { return false; }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override {
        const bool begins = withWriteWait(writeWait_, 5000, [&](int ms) {
            allowed.push_back(ms);
            if (clock >= freeAt) return true;
            const bool inTime = freeAt <= clock + ms;
            clock = inTime ? freeAt : clock + ms + late;
            return inTime;
        });
        if (begins) return inner.write();
        ++failed;
        return mg::Result<std::unique_ptr<StoreTransaction>>::fail("ws.store.busy", "another program holds the song");
    }
};

mg::Composition song(int pitch) {
    mg::Composition c;
    c.title = "Held song";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

struct Fixture {
    HeldStore store;
    WriteWait wait{5000, [this] { return store.clock; }};
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    std::vector<SessionId> sessions;

    bool init(int count, bool running) {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok() || !b->edit(song(60), "first").ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker);
        auto c = CheckpointScheduler::create(*svc, "main", &tracker, {}, 0);
        if (!a.ok() || !c.ok()) return false;
        autosave.emplace(std::move(a).take());
        checkpoints.emplace(std::move(c).take());
        SessionService service(store);
        for (int i = 0; i < count; ++i) {
            mg::orch::DurableSessionConfig cfg;
            cfg.branch = "main";
            auto made = service.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
            if (!made.ok()) return false;
            sessions.push_back(made->record.id);
            if (!running) continue;
            const auto form = made->task("form@song")->record.id;
            if (!service.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok() ||
                !service.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok())
                return false;
        }
        store.allowed.clear();
        return true;
    }
    ShutdownReport close(bool share = true) {
        const SharedWriteWait shared(share ? &store : nullptr, &wait);
        ShutdownInputs in;
        in.service = &*svc;
        in.autosave = &*autosave;
        in.checkpoints = &*checkpoints;
        in.keepUnsaved = [] { return mg::okStatus(); };
        return gracefulShutdown(in, 1000);
    }
    int storedPitch() { return svc->snapshot("main")->envelope.score.tracks.front().notes.front().pitch; }
    int interrupted() {
        SessionService service(store);
        int n = 0;
        for (const auto& id : sessions) n += service.load(id)->record.status == SessionStatus::Interrupted ? 1 : 0;
        return n;
    }
};

constexpr std::int64_t kNeverFree = 1000000000;

int checkSharedWait() {
    Fixture f;
    CHECK(f.init(3, true));
    f.autosave->completed(song(72), "waiting edit", 0);
    f.store.freeAt = kNeverFree;
    const auto r = f.close();
    CHECK(f.store.allowed == (std::vector<int>{5000, 250, 250, 250}));  // the edit and the three sessions, each tried
    CHECK(f.store.clock == 5750);
    CHECK(!r.clean && !r.closeCheckpoint && r.failures.size() == 4);  // each of them is told
    CHECK(f.autosave->hasPending() && f.storedPitch() == 60 && f.interrupted() == 0);
    return 0;
}

int checkShortWaitsEnd(int late) {
    Fixture f;
    f.store.late = late;
    CHECK(f.init(6, true));
    f.autosave->completed(song(72), "waiting edit", 0);
    f.store.freeAt = kNeverFree;
    const auto r = f.close();
    CHECK(f.store.allowed == (std::vector<int>{5000, 250, 250, 250, 250, 0, 0}));  // every write is tried
    CHECK(f.store.clock == 6000 + 7 * late);
    CHECK(!r.clean && r.failures.size() == 7);
    return 0;
}

int checkShortForeignWrite() {
    Fixture f;
    CHECK(f.init(0, false));
    const SharedWriteWait shared(&f.store, &f.wait);
    f.store.freeAt = 4900;
    CHECK(f.store.write().ok());
    f.store.freeAt = f.store.clock + 200;
    CHECK(f.store.write().ok());
    CHECK(f.store.allowed == (std::vector<int>{5000, 250}));
    return 0;
}

int checkUsualWaitOutside() {
    Fixture f;
    CHECK(f.init(3, true));
    f.autosave->completed(song(72), "waiting edit", 0);
    f.store.freeAt = kNeverFree;
    (void)f.close(false);
    CHECK(f.store.allowed == (std::vector<int>{5000, 5000, 5000, 5000}));
    f.store.allowed.clear();
    (void)f.close();
    CHECK(!f.store.write().ok());  // after the block
    CHECK(f.store.allowed == (std::vector<int>{5000, 250, 250, 250, 5000}));
    return 0;
}

int checkShortHold() {
    Fixture f;
    CHECK(f.init(3, true));
    f.autosave->completed(song(72), "waiting edit", 0);
    f.store.freeAt = 2000;
    const auto r = f.close();
    CHECK(r.clean && r.failures.empty() && r.closeCheckpoint);
    CHECK(f.store.allowed == (std::vector<int>{5000, 3000, 3000, 3000, 3000}));
    CHECK(f.storedPitch() == 72 && f.interrupted() == 3 && f.store.failed == 0);
    return 0;
}

int checkFreeBetweenWrites() {
    Fixture f;
    CHECK(f.init(3, true));
    f.autosave->completed(song(72), "waiting edit", 0);
    f.store.freeAt = 5001;  // the edit gives up at 5000
    const auto r = [&] {
        const SharedWriteWait shared(&f.store, &f.wait);
        ShutdownInputs in;
        in.service = &*f.svc;
        in.autosave = &*f.autosave;
        in.checkpoints = &*f.checkpoints;
        in.keepUnsaved = [&] {
            f.store.clock = 6000;  // the other program lets go
            return mg::okStatus();
        };
        return gracefulShutdown(in, 1000);
    }();
    CHECK(f.store.allowed == (std::vector<int>{5000, 250, 250, 250}));
    CHECK(f.store.failed == 1 && f.interrupted() == 3);  // free by now, so stored without waiting
    CHECK(!r.clean && r.failures.size() == 1 && f.autosave->hasPending());
    f.wait.renew();  // Retry save
    f.store.allowed.clear();
    CHECK(f.close().clean && f.storedPitch() == 72);
    CHECK(f.store.allowed == (std::vector<int>{5000, 5000}));  // the edit and the close record; no session is left to mark
    return 0;
}

int checkNothingToRecord() {
    Fixture f;
    CHECK(f.init(3, false));
    CHECK(f.close().clean);
    CHECK(f.store.allowed == (std::vector<int>{5000}));  // only the close record
    CHECK(f.interrupted() == 0);
    f.store.allowed.clear();
    f.wait.renew();
    f.store.freeAt = kNeverFree;
    const auto r = f.close();
    CHECK(f.store.allowed == (std::vector<int>{5000}));
    CHECK(!r.clean && r.failures.size() == 1);
    return 0;
}

int checkMemoryStore() {
    MemoryWorkspaceStore store(false, std::chrono::milliseconds(60000));
    auto held = store.write();
    CHECK(held.ok());
    WriteWait none(0, {}, 0, 0);
    bool busy = false;
    std::thread([&] {
        const SharedWriteWait shared(&store, &none);
        auto w = store.write();  // with its usual minute this test would not end in time
        busy = !w.ok() && w.error().code == "ws.store.busy";
    }).join();
    CHECK(busy);
    WriteWait w(100, [] { return 0; }, 0, 0);
    w.waited(-5);
    CHECK(w.left() == 100);
    w.waited(130);
    CHECK(w.left() == 0);
    w.renew();
    CHECK(w.left() == 100);
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg5402_close_wait_core_check) {
    if (checkSharedWait() || checkShortWaitsEnd(0) || checkShortWaitsEnd(40) || checkShortForeignWrite() || checkUsualWaitOutside() || checkShortHold() || checkFreeBetweenWrites() || checkNothingToRecord() || checkMemoryStore()) return 1;
    std::printf("mg5402_close_wait_check: OK\n");
    return 0;
}
