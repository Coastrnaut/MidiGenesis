#pragma once
// Periodic checkpoint (MG-343). Contract: specs/343-mg-343-periodic-checkpoint/contracts/checkpoint-scheduler.md;
// decision: autocreator.md section 5 "Commit protocol and recovery" item 4 ("every 10 seconds checkpoint dirty
// draft/session data, plus stage transitions and close; no timer-only persistence for costly AI outcomes").
// - Draft and session metadata (MGL source draft, composer session record, studio view) are held in a DraftBundle
//   overlay on top of the latest stored bundle. Changing a key marks the scheduler dirty; nothing is written then.
// - MG-4743: while a newer stored text is damaged or could not be checked, nothing is built on an older one. draft() still gives the
//   older one of a damaged text, for showing it. A record then holds no draft until something new is set, and then only that, so the
//   text that could not be read stays the newest one of the branch as long as possible. When the stored text can be read again,
//   a record holds it together with what was set.
// - tick(now) writes one checkpoint (reason timer) when dirty and at least `intervalMs` (default 10000, 2000..60000)
//   passed since the last checkpoint attempt; a clean scheduler never writes. stage() and close() write at once
//   (reasons stage and close), dirty or not, so the boundary is recorded. saveNow() writes a manual checkpoint.
// - Checkpoints never create versions: accepted edits stay event-driven (MG-342). Keys reserved for AI outcomes
//   ("candidate.*", "proposal.*", "result.*") are refused (ws.checkpoint.kind): costly results are made durable by the
//   request journal receipt before they are shown (MG-339), never by a timer.
// - A failed checkpoint keeps the overlay dirty, is sticky in the view until a later checkpoint succeeds and is
//   reported to the SaveTracker as a failure (critical persistence unavailable: paid work pauses). A later success
//   clears only the failure this scheduler reported (SaveTracker::clearFailure) and never marks edits saved (the
//   tracker's saved state belongs to version commits).
// Time is supplied by the caller in milliseconds. Not thread-safe: use it on the thread that owns the store.
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr std::int64_t kDefaultCheckpointIntervalMs = 10000;
inline constexpr std::int64_t kMinCheckpointIntervalMs = 2000;
inline constexpr std::int64_t kMaxCheckpointIntervalMs = 60000;

struct CheckpointOptions {
    std::int64_t intervalMs = kDefaultCheckpointIntervalMs;
    std::optional<SessionId> session;  // MG-2181: origin session recorded on every checkpoint this scheduler writes
};
Status validateCheckpointOptions(const CheckpointOptions& options);  // ws.checkpoint.options

struct CheckpointView {
    bool dirty = false;
    std::uint64_t checkpoints = 0;  // successful checkpoints written by this scheduler
    std::uint64_t failures = 0;
    std::optional<std::int64_t> lastAttemptMs;
    std::optional<CheckpointRecord> last;  // last successful checkpoint
    std::optional<Error> error;            // sticky until the next successful checkpoint
};

class CheckpointScheduler {
public:
    // Loads the latest stored bundle of `branch` as the overlay base. Errors: ws.checkpoint.options. A text that can't be read or
    // checked is no error (heldBack()), so that it never stops an opening or a change of the branch.
    static Result<CheckpointScheduler> create(WorkspaceService& service, std::string branch, SaveTracker* tracker,
                                              CheckpointOptions options, std::int64_t nowMs);

    // Marks dirty only when the text differs. Errors: ws.checkpoint.kind (reserved key), ws.draft.key, ws.draft.limit.
    Status setDraft(std::string key, std::string text);
    void eraseDraft(std::string_view key);
    std::optional<std::string> draft(std::string_view key) const;
    const DraftBundle& bundle() const { return bundle_; }  // held back: only what was set here

    // Why the stored text is not the base (ws.blob.* a newer one is damaged), or nothing. A caller that writes a new text for a
    // branch that nobody sees refuses then.
    const std::optional<Error>& heldBack() const { return heldBack_; }
    // For a caller whose own look at the stored text failed: draft() gives nothing of it from now on, and no record loses it.
    void holdBack(Error why);

    std::optional<std::int64_t> nextDue() const;  // empty while clean
    // Writes a timer checkpoint when dirty and due; returns the record written, nothing otherwise.
    Result<std::optional<CheckpointRecord>> tick(std::int64_t nowMs);
    Result<CheckpointRecord> stage(std::int64_t nowMs);
    Result<CheckpointRecord> close(std::int64_t nowMs);
    Result<CheckpointRecord> saveNow(std::int64_t nowMs);  // reason manual
    const CheckpointView& view() const { return view_; }
    const CheckpointOptions& options() const { return options_; }

private:
    CheckpointScheduler(WorkspaceService& s, std::string b, SaveTracker* t, CheckpointOptions o)
        : service_(&s), branch_(std::move(b)), tracker_(t), options_(o) {}
    Result<CheckpointRecord> write(CheckpointReason reason, std::int64_t nowMs);

    WorkspaceService* service_;
    std::string branch_;
    SaveTracker* tracker_;
    CheckpointOptions options_;
    // What the next record holds; nothing when it has no text to store.
    Result<std::optional<std::string>> recordText();

    DraftBundle bundle_;
    std::optional<Error> heldBack_;
    DraftBundle older_;  // shown, never stored, while a newer text is damaged
    std::int64_t baseMs_ = 0;
    CheckpointView view_;
};

// True for draft keys reserved for AI outcomes (never checkpointed by a timer).
bool isReservedOutcomeKey(std::string_view key);

}  // namespace mg::ws
