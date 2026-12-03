// MG-548 Qt-free check of the memory budget: validation and megabyte conversion, the song-copy estimate, and the byte
// cap on the legacy undo history (bytes never above the cap after any push, the current state kept, an oversized copy
// keeps only the current state, a cap change trims at once, dropped steps counted, cap 0 = the old step-only limit).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/memory_budget.h"
#include "midigenesis/core/project.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

static_assert(kMiB == 1024ull * 1024ull);
static_assert(kDefaultUndoHistoryBytes == 512 * kMiB && kDefaultRenderCacheBytes == 256 * kMiB);
static_assert(kMinBudgetBytes == 16 * kMiB && kMaxBudgetBytes == 64ull * 1024ull * kMiB);

Composition song(int notes, int pitchShift = 0) {
    Composition c;
    c.title = "Budget";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 40 + (i + pitchShift) % 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int checkBudget() {
    CHECK(validateMemoryBudget({}).ok());
    CHECK(validateMemoryBudget({kMinBudgetBytes, kMaxBudgetBytes}).ok());
    for (MemoryBudget bad : {MemoryBudget{0, kDefaultRenderCacheBytes}, MemoryBudget{kMinBudgetBytes - 1, kDefaultRenderCacheBytes},
                             MemoryBudget{kDefaultUndoHistoryBytes, kMaxBudgetBytes + 1}}) {
        auto st = validateMemoryBudget(bad);
        CHECK(!st.ok() && st.error().code == "memory.options");
    }
    auto m = memoryBudgetFromMegabytes(1024, 64);
    CHECK(m.ok() && m->undoHistoryBytes == 1024 * kMiB && m->renderCacheBytes == 64 * kMiB);
    CHECK(!memoryBudgetFromMegabytes(-5, 64).ok() && !memoryBudgetFromMegabytes(512, 15).ok());
    CHECK(!memoryBudgetFromMegabytes(512, 65537 * 1024ll).ok());
    return 0;
}

int checkEstimate() {
    const auto e0 = estimateBytes(song(0));
    const auto e1k = estimateBytes(song(1000));
    const auto e10k = estimateBytes(song(10000));
    CHECK(e0 > 0 && e1k > e0 && e10k > e1k);
    CHECK(e10k - e0 >= 10000 * sizeof(Note));                 // at least the note storage
    CHECK(e10k - e0 <= 10000 * (sizeof(Note) * 2 + 64));      // and not wildly more
    std::printf("estimate: 0 notes %llu B, 1,000 notes %llu B, 10,000 notes %llu B (sizeof(Note) %zu)\n",
                static_cast<unsigned long long>(e0), static_cast<unsigned long long>(e1k), static_cast<unsigned long long>(e10k),
                sizeof(Note));
    return 0;
}

int checkHistoryCap() {
    const Composition base = song(5000);
    const std::uint64_t one = estimateBytes(base);
    UndoHistory h(200);
    h.setByteCap(one * 4 + one / 2);  // room for 4 copies
    std::size_t violations = 0;
    for (int i = 0; i < 30; ++i) {
        h.push(song(5000, i), "edit " + std::to_string(i));
        if (h.bytes() > h.byteCap()) ++violations;
    }
    CHECK(violations == 0);
    CHECK(h.size() == 4 && h.droppedForMemory() == 26);
    CHECK(h.current() && h.currentLabel() == "edit 29");
    CHECK(h.canUndo());
    // Undo walks back only through the kept steps.
    int undos = 0;
    while (h.undo()) ++undos;
    CHECK(undos == 3 && h.currentLabel() == "edit 26");
    while (h.redo()) {}
    CHECK(h.currentLabel() == "edit 29");
    // A smaller cap trims at once and keeps the current state.
    h.setByteCap(one * 2 + one / 2);
    CHECK(h.size() == 2 && h.bytes() <= h.byteCap() && h.currentLabel() == "edit 29" && h.droppedForMemory() == 28);
    // A cap smaller than one copy keeps only the current state (no undo).
    h.setByteCap(one / 2);
    CHECK(h.size() == 1 && !h.canUndo() && h.currentLabel() == "edit 29");
    h.push(song(5000, 99), "big");
    CHECK(h.size() == 1 && h.currentLabel() == "big");
    // Cap 0: the step limit only (previous behaviour).
    UndoHistory plain(5);
    for (int i = 0; i < 8; ++i) plain.push(song(100, i), "p");
    CHECK(plain.size() == 5 && plain.droppedForMemory() == 0 && plain.byteCap() == 0);
    // Undo in the middle then push: the redo tail is discarded and its bytes are released.
    UndoHistory mid(200);
    mid.setByteCap(one * 10);
    for (int i = 0; i < 5; ++i) mid.push(song(5000, i), "m");
    mid.undo();
    mid.undo();
    const auto before = mid.bytes();
    mid.push(song(5000, 50), "branch");
    CHECK(mid.size() == 4 && mid.bytes() < before + one / 2 + 1);
    const std::string text = describeHistoryLimit(4, 26, 512 * kMiB);
    CHECK(text.find("last 4 steps") != std::string::npos && text.find("512 MB") != std::string::npos);
    std::printf("history cap: 30 edits of a 5,000-note song with room for 4 copies -> kept 4, dropped 26, 0 violations\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(memory_budget_core_check) {
    if (checkBudget()) return 1;
    if (checkEstimate()) return 1;
    if (checkHistoryCap()) return 1;
    std::puts("memory_budget_check: OK");
    return 0;
}
