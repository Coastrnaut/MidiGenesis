// MG-4201: a read of the consent store survives the moment another program's write replaces it. On Windows the file
// cannot be opened while a rename replaces it, and a read used to fail at once with ws.consent.store_io. A read now tries
// the open again within the store's lock wait. A store that stays unopenable still ends with that refusal and never
// counts as consent; a damaged or missing store is answered at once, as before. Writes from several threads at once lose
// no consent. Cases: held (ac02), unreadable (ac03), no_loss (ac04). Planted fault: load() with one attempt fails
// `held` (specs/4201-.../quickstart.md step 4). Registered in tests/privacy_provider.cmake. Qt-free, no network.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "midigenesis/workspace/consent_store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg::ws;
using Clock = std::chrono::steady_clock;

namespace {
const UtcTime kAt{1766361600000};  // 2025-12-22T00:00:00.000Z
constexpr const char* kProvider = "claude@api.anthropic.com";
constexpr const char* kDest = "https://api.anthropic.com:443";

long long msSince(Clock::time_point t0) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0).count();
}

#ifdef _WIN32
// Holds `path` open with no sharing for `holdMs`, the way a rename in progress makes it unopenable. ready is set once
// the handle is open, so the caller's read is sure to meet it.
void holdOpen(const fs::path& path, int holdMs, std::atomic<int>& ready) {
    HANDLE h = CreateFileW(path.wstring().c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    ready.store(h == INVALID_HANDLE_VALUE ? -1 : 1);
    if (h == INVALID_HANDLE_VALUE) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(holdMs));
    CloseHandle(h);
}
bool waitReady(const std::atomic<int>& ready) {
    while (ready.load() == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return ready.load() == 1;
}

// Holds `path` open with no sharing until close(), so that no call in between can meet the end of the hold, however slow the machine is.
struct HeldOpen {
    explicit HeldOpen(const fs::path& path)
        : handle(CreateFileW(path.wstring().c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
    ~HeldOpen() { close(); }
    HeldOpen(const HeldOpen&) = delete;
    HeldOpen& operator=(const HeldOpen&) = delete;
    bool works() const { return handle != INVALID_HANDLE_VALUE; }
    void close() {
        if (works()) CloseHandle(handle);
        handle = INVALID_HANDLE_VALUE;
    }
    HANDLE handle;
};
#endif

bool fresh(const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    return fs::create_directories(dir, ec) && !ec;
}

// ac02: a store held unopenable for less than the wait is read, both outside the lock and inside a write.
int caseHeld(const fs::path& work) {
#ifdef _WIN32
    CHECK(fresh(work / "held"));
    ConsentStoreOptions o;
    o.lockWait = std::chrono::milliseconds(2000);
    ConsentStoreFile store(work / "held" / "consent.json", o);
    CHECK(store.recordProvider(kProvider, kDest, "m1", "studio", kAt).ok());
    {
        std::atomic<int> ready{0};
        std::thread t(holdOpen, store.path(), 300, std::ref(ready));
        CHECK(waitReady(ready));
        auto g = store.findProvider(kProvider, kDest, "m1");  // a read outside the lock
        t.join();
        if (!g.ok()) std::fprintf(stderr, "held read refused: %s %s\n", g.error().code.c_str(), g.error().message.c_str());
        CHECK(g.ok() && g.value().has_value());
    }
    {
        std::atomic<int> ready{0};
        std::thread t(holdOpen, store.path(), 300, std::ref(ready));
        CHECK(waitReady(ready));
        auto st = store.recordProvider(kProvider, kDest, "m2", "studio", kAt);  // a read inside a write
        t.join();
        if (!st.ok()) std::fprintf(stderr, "held write refused: %s %s\n", st.error().code.c_str(), st.error().message.c_str());
        CHECK(st.ok());
        auto g = store.findProvider(kProvider, kDest, "m2");
        CHECK(g.ok() && g.value().has_value());
    }
    std::printf("mg4201_consent_read_check: OK held\n");
#else
    (void)work;
    std::printf("mg4201_consent_read_check: skip (no unopenable moment on this platform)\nmg4201_consent_read_check: OK held\n");
#endif
    return 0;
}

// ac03: a store that stays unopenable ends with ws.consent.store_io after the wait; a damaged store and a missing store
// are answered at once. None counts as consent.
int caseUnreadable(const fs::path& work) {
    CHECK(fresh(work / "unreadable"));
    ConsentStoreOptions o;
    o.lockWait = std::chrono::milliseconds(200);
#ifdef _WIN32
    {
        ConsentStoreFile store(work / "unreadable" / "held.json", o);
        CHECK(store.recordProvider(kProvider, kDest, "m1", "studio", kAt).ok());
        const auto before = fs::file_size(store.path());
        HeldOpen held(store.path());
        CHECK(held.works());
        auto t0 = Clock::now();
        auto snap = store.load();
        const long long loadMs = msSince(t0);
        t0 = Clock::now();
        auto g = store.findProvider(kProvider, kDest, "m1");
        const long long findMs = msSince(t0);
        auto st = store.recordProvider(kProvider, kDest, "m9", "studio", kAt);
        held.close();
        std::fprintf(stderr, "held store: load %s, find %s, record %s\n", snap.ok() ? "ok" : snap.error().code.c_str(),
                     g.ok() ? "ok" : g.error().code.c_str(), st.ok() ? "ok" : st.error().code.c_str());
        CHECK(!snap.ok() && snap.error().code == "ws.consent.store_io" &&
              snap.error().message == "the consent store cannot be opened");
        CHECK(loadMs >= 200);
        CHECK(!g.ok() && g.error().code == "ws.consent.store_io" && findMs >= 200);  // never a grant
        CHECK(!st.ok() && st.error().code == "ws.consent.store_io");
        CHECK(fs::file_size(store.path()) == before);  // nothing was written
        auto none = store.findProvider(kProvider, kDest, "m9");
        CHECK(none.ok() && !none.value().has_value());
    }
#else
    std::printf("mg4201_consent_read_check: skip held-too-long (no unopenable moment on this platform)\n");
#endif
    {
        const fs::path bad = work / "unreadable" / "damaged.json";
        { std::ofstream(bad, std::ios::binary) << "{ not a consent store"; }
        ConsentStoreOptions slow;
        slow.lockWait = std::chrono::milliseconds(2000);
        ConsentStoreFile store(bad, slow);
        const auto t0 = Clock::now();
        auto g = store.findProvider(kProvider, kDest, "m1");
        CHECK(!g.ok() && g.error().code == "ws.consent.store_damaged");
        CHECK(msSince(t0) < 1000);  // no wait
    }
    {
        ConsentStoreOptions slow;
        slow.lockWait = std::chrono::milliseconds(2000);
        ConsentStoreFile store(work / "unreadable" / "missing.json", slow);
        const auto t0 = Clock::now();
        auto g = store.findProvider(kProvider, kDest, "m1");
        CHECK(g.ok() && !g.value().has_value());
        CHECK(msSince(t0) < 1000);  // no wait
    }
    std::printf("mg4201_consent_read_check: OK unreadable\n");
    return 0;
}

// ac04: 4 threads record 25 grants each in one store at once; all 100 are there afterwards.
int caseNoLoss(const fs::path& work) {
    CHECK(fresh(work / "no_loss"));
    const fs::path path = work / "no_loss" / "consent.json";
    std::atomic<int> failures{0};
    std::vector<std::thread> threads;
    for (int w = 0; w < 4; ++w)
        threads.emplace_back([&, w] {
            ConsentStoreFile store(path);
            for (int i = 0; i < 25; ++i) {
                const std::string dest = "https://writer" + std::to_string(w) + "-" + std::to_string(i) + ".example:443";
                auto st = store.recordProvider(kProvider, dest, "m1", "studio", kAt);
                if (!st.ok()) {
                    std::fprintf(stderr, "writer %d grant %d: %s %s\n", w, i, st.error().code.c_str(), st.error().message.c_str());
                    ++failures;
                }
            }
        });
    for (auto& t : threads) t.join();
    CHECK(failures.load() == 0);
    ConsentStoreFile store(path);
    auto all = store.providerGrants();
    CHECK(all.ok() && all.value().size() == 100);
    std::printf("mg4201_consent_read_check: OK no_loss\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4201_consent_read_check, int argc, char** argv) {
    CHECK(argc >= 3);
    const std::string which = argv[1];
    const fs::path work = fs::path(argv[2]);
    std::error_code ec;
    fs::create_directories(work, ec);
    if (which == "held") return caseHeld(work);
    if (which == "unreadable") return caseUnreadable(work);
    if (which == "no_loss") return caseNoLoss(work);
    std::fprintf(stderr, "mg4201_consent_read_check: unknown case %s\n", which.c_str());
    return 2;
}
