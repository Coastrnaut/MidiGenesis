// MG-1295 (backlog.cap_0009.ac01): the person's note move on the MG-543 million-note song (notes1m) is timed in three
// separate stages - preview, release-to-commit (the version stored) and the person's Undo - and Undo must restore the
// original note multiset. Timing budgets are enforced in optimized builds only. Plants on a small song: a fast preview
// with a slow store and a slow Undo fails naming both stages (not the preview); an Undo that restores nothing fails on
// the multiset; an edit that changes nothing is refused. Memory workspace, Qt-free; nothing is sent.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/commit_undo_bench.h"
#include "midigenesis/workspace/service.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::ws;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

bool has(const std::vector<std::string>& v, const char* s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// The move: the first note of the third track (or the last track) one semitone up.
Composition moveOneNote(const Composition& c) {
    Composition e = c;
    auto& t = e.tracks[e.tracks.size() > 2 ? 2 : e.tracks.size() - 1];
    if (!t.notes.empty()) t.notes.front().pitch = t.notes.front().pitch < 127 ? t.notes.front().pitch + 1 : 126;
    return e;
}

struct Song {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> service;
    std::optional<DocumentBridge> bridge;
    explicit Song(const Composition& c) {
        service.emplace(WorkspaceService::create(store, "bench").take());
        bridge.emplace(DocumentBridge::attach(*service).take());
        if (!bridge->edit(c, "seed").ok()) std::printf("seed failed\n");
    }
};

void millionNotes() {
    auto c = roll::makeStressCase("notes1m");
    EXPECT(c.ok());
    if (!c.ok()) return;
    Song s(c.value());
#if defined(NDEBUG)
    const bool enforce = true;
#else
    const bool enforce = false;  // unoptimized builds report the figures only
#endif
    auto r = measureCommitUndo(*s.bridge, moveOneNote, CommitUndoBudgets{}, {}, enforce);
    EXPECT(r.ok());
    if (!r.ok()) return;
    std::printf("notes1m: %s\n", r->text.c_str());
    EXPECT(r->notes >= 1000000);
    EXPECT(r->previewRan && r->commitRan && r->undoRan);  // three separate figures
    EXPECT(r->versionsAdded == 2);
    EXPECT(r->changedByEdit && r->restoredByUndo);
    EXPECT(noteMultiset(s.bridge->score()) == noteMultiset(c.value()));
    EXPECT(r->error.empty());
    EXPECT(r->overBudget.empty());
    EXPECT(r->pass);
}

void plants() {
    const Composition small = mgtest::modeSong();
    const CommitUndoBudgets tight{50.0, 50.0, 50.0};
    const auto slow = std::chrono::milliseconds(120);

    {   // honest stages on the small song pass the tight budgets
        Song s(small);
        auto r = measureCommitUndo(*s.bridge, moveOneNote, tight);
        EXPECT(r.ok() && r->pass);
    }
    {   // fast preview, slow store and slow Undo
        Song s(small);
        CommitUndoStages st;
        st.commit = [&](DocumentBridge& b, Composition e) -> Status {
            std::this_thread::sleep_for(slow);
            auto c = b.edit(std::move(e), "slow store");
            return c.ok() ? okStatus() : Status(c.error());
        };
        st.undo = [&](DocumentBridge& b) -> Status {
            std::this_thread::sleep_for(slow);
            auto u = b.undo();
            return u.ok() ? okStatus() : Status(u.error());
        };
        auto r = measureCommitUndo(*s.bridge, moveOneNote, tight, st);
        EXPECT(r.ok());
        if (r.ok()) {
            EXPECT(!r->pass);
            EXPECT(has(r->overBudget, "release-to-commit") && has(r->overBudget, "undo") && !has(r->overBudget, "preview"));
            EXPECT(r->restoredByUndo);  // the content is right; only the time fails
            EXPECT(r->text.find("over budget: release-to-commit undo") != std::string::npos);
        }
    }
    {   // an Undo that restores nothing
        Song s(small);
        CommitUndoStages st;
        st.undo = [](DocumentBridge&) -> Status { return okStatus(); };
        auto r = measureCommitUndo(*s.bridge, moveOneNote, tight, st);
        EXPECT(r.ok() && !r->pass && !r->restoredByUndo && r->versionsAdded == 1);
    }
    {   // an edit that changes nothing is refused before anything is committed
        Song s(small);
        const auto token = s.bridge->token();
        auto r = measureCommitUndo(*s.bridge, [](const Composition& c) { return c; }, tight);
        EXPECT(!r.ok() && r.error().code == "bench.edit.unchanged");
        EXPECT(s.bridge->token() == token);
    }
    {   // a commit error is reported, Undo does not run
        Song s(small);
        CommitUndoStages st;
        st.commit = [](DocumentBridge&, Composition) -> Status { return Status::fail("ws.store.read_only", "planted"); };
        auto r = measureCommitUndo(*s.bridge, moveOneNote, tight, st);
        EXPECT(r.ok() && !r->pass && r->error == "ws.store.read_only" && !r->undoRan);
    }
}
}  // namespace

MG_TEST_MAIN(commit_undo_bench_check) {
    plants();
    millionNotes();
    if (g_fail) return 1;
    std::printf("commit_undo_bench_check: OK\n");
    return 0;
}
