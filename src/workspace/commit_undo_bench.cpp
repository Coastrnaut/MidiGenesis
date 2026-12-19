// MG-1295 commit and Undo bench. See commit_undo_bench.h.
#include "midigenesis/workspace/commit_undo_bench.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <tuple>

namespace mg::ws {

namespace {
using Clock = std::chrono::steady_clock;
double msSince(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }

std::string fmt(double ms) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", ms);
    return buf;
}
}  // namespace

std::vector<std::uint64_t> noteMultiset(const Composition& c) {
    // One 64-bit key per note would collide for large ticks, so each note contributes five words in a fixed order and
    // the note records (not the words) are sorted.
    struct Key {
        std::uint64_t track, start, duration, pitch, velocity;
        auto tie() const { return std::tie(track, start, duration, pitch, velocity); }
        bool operator<(const Key& o) const { return tie() < o.tie(); }
    };
    std::vector<Key> keys;
    std::size_t total = 0;
    for (const auto& t : c.tracks) total += t.notes.size();
    keys.reserve(total);
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        for (const auto& n : c.tracks[i].notes)
            keys.push_back({i, static_cast<std::uint64_t>(n.start), static_cast<std::uint64_t>(n.duration), static_cast<std::uint64_t>(n.pitch),
                            static_cast<std::uint64_t>(n.velocity)});
    std::sort(keys.begin(), keys.end());
    std::vector<std::uint64_t> out;
    out.reserve(keys.size() * 5);
    for (const auto& k : keys) out.insert(out.end(), {k.track, k.start, k.duration, k.pitch, k.velocity});
    return out;
}

Result<CommitUndoReport> measureCommitUndo(DocumentBridge& bridge, const std::function<Composition(const Composition&)>& edit,
                                           const CommitUndoBudgets& budgets, const CommitUndoStages& stages, bool enforceTiming) {
    CommitUndoReport r;
    const Composition before = bridge.score();
    const auto original = noteMultiset(before);
    r.notes = original.size() / 5;

    // Preview: the edited song is built in memory (the drag's preview).
    auto t0 = Clock::now();
    Composition edited = stages.preview ? stages.preview(before) : edit(before);
    r.previewMs = msSince(t0);
    r.previewRan = true;
    r.changedByEdit = noteMultiset(edited) != original;
    if (!r.changedByEdit) return Error{"bench.edit.unchanged", "the edit leaves every note as it was; nothing was committed"};

    // Release-to-commit: the version is stored through the shared workspace path.
    const std::string token0 = bridge.token();
    t0 = Clock::now();
    Status committed = stages.commit ? stages.commit(bridge, std::move(edited))
                                     : [&]() -> Status {
                                           auto c = bridge.edit(std::move(edited), "bench move");
                                           return c.ok() ? okStatus() : Status(c.error());
                                       }();
    r.commitMs = msSince(t0);
    r.commitRan = true;
    if (!committed.ok()) r.error = committed.error().code;
    const std::string token1 = bridge.token();
    if (token1 != token0) ++r.versionsAdded;

    // The person's Undo.
    if (r.error.empty()) {
        t0 = Clock::now();
        Status undone = stages.undo ? stages.undo(bridge) : [&]() -> Status {
            auto u = bridge.undo();
            return u.ok() ? okStatus() : Status(u.error());
        }();
        r.undoMs = msSince(t0);
        r.undoRan = true;
        if (!undone.ok()) r.error = undone.error().code;
        if (bridge.token() != token1) ++r.versionsAdded;
    }
    r.restoredByUndo = r.undoRan && noteMultiset(bridge.score()) == original;

    if (enforceTiming) {
        if (r.previewMs > budgets.previewMs) r.overBudget.push_back("preview");
        if (r.commitRan && r.commitMs > budgets.commitMs) r.overBudget.push_back("release-to-commit");
        if (r.undoRan && r.undoMs > budgets.undoMs) r.overBudget.push_back("undo");
    }
    r.pass = r.error.empty() && r.changedByEdit && r.restoredByUndo && r.overBudget.empty();

    r.text = "preview " + fmt(r.previewMs) + " ms; release-to-commit " + (r.commitRan ? fmt(r.commitMs) + " ms" : std::string("not run")) +
             "; undo " + (r.undoRan ? fmt(r.undoMs) + " ms" : std::string("not run")) + "; " + std::to_string(r.notes) +
             " notes; notes restored: " + (r.restoredByUndo ? "yes" : "no");
    if (!r.overBudget.empty()) {
        r.text += "; over budget:";
        for (const auto& s : r.overBudget) r.text += " " + s;
    }
    if (!enforceTiming) r.text += "; timing budgets not applied";
    if (!r.error.empty()) r.text += "; error " + r.error;
    return r;
}

}  // namespace mg::ws
