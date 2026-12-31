#pragma once
// MGL patch transactions (MG-159). Contract: specs/159-mg-159-mgl-patches/contracts/transaction.md and mgl-ast-v1.md §9.8.
// Typed musical operations (replace motif, revise chord, regenerate phrase, adjust track) on a project = MGL plan + its
// compiled composition. A transaction names the revision it was prepared against (optimistic check), runs all operations on
// a copy and replaces the project only when every operation succeeds; locked tracks, sections, chords and notes are never
// changed (typed refusal). Receipts carry a semantic diff and an exact undo snapshot. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr int kPatchFormatVersion = 1;
inline constexpr std::size_t kMaxTxOps = 256;
// MG-5404: the rule by which regenerate_phrase and replace_motif choose the notes of their bars. 0 = by the start tick (every patch before MG-5404);
// 1 = an early first note belongs to the bar after the line (core/owned_bars.h).
using mg::kEarlyNotesRule;

struct Project {
    Document plan;
    Composition score;
};

// "r1-" + SHA-256 hex of dumpCanonical(plan) + "\n" + toJson(score).dump().
std::string revisionOf(const Project& p);

enum class TxOpKind { ReplaceMotif, ReviseChord, RegeneratePhrase, AdjustTrack };
std::string txOpName(TxOpKind k);  // replace_motif | revise_chord | regenerate_phrase | adjust_track

struct TxOp {
    TxOpKind kind = TxOpKind::AdjustTrack;
    // replace_motif
    std::string theme;
    std::vector<std::string> motif;  // pitch names or "r"
    std::vector<Duration> rhythm;
    std::optional<IntervalMotif> intervals;
    // revise_chord
    std::string harmony;
    int bar = 0;  // 1-based over the expanded progression
    std::vector<std::string> chords;
    // regenerate_phrase / adjust_track
    std::string track;
    std::optional<std::string> section;
    std::optional<int> from, to;  // MGL bars (regenerate_phrase)
    std::optional<std::uint64_t> seed;
    std::optional<int> earlyNotes = kEarlyNotesRule;  // "early_notes" of regenerate_phrase and replace_motif; unset (only in a stored patch) = 0
    std::optional<int> program;         // 0..127; MG-1981: the plan's INSTRUMENT follows it (catalogue name or removed)
    std::optional<int> channel;         // 1..16
    std::optional<std::string> engine;  // registered strategy id ("" clears)
    std::optional<bool> mute;
    std::optional<int> transpose;       // -127..127 semitones
    std::optional<int> velocityOffset;  // -126..126, result clamped to 1..127
    // MG-4160: adjust_track only, in memory: the track's whole PARAM map (used by mgl::planFill). Never parsed from or written
    // to patch JSON; unset leaves the PARAMs as they are.
    std::optional<std::map<std::string, double>> params;
};

struct Transaction {
    std::string baseRevision;
    std::vector<TxOp> ops;  // 1..256
    // MG-1544 ("guard_pad_bass": bool, "one_note_riff": [role, ...] of the patch JSON): switches the song's pad and bass
    // guard before the operations and stores it with the score, so regenerate_phrase and every later candidate keep it.
    // Unset (and absent in the JSON): the score's stored setting.
    std::optional<bool> guardPadBass;
    std::vector<TrackRole> oneNoteRiff;
};

struct TxLoadResult {
    std::optional<Transaction> transaction;
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return transaction.has_value(); }
};

// A new request: an operation that names no rule gets kEarlyNotesRule.
TxLoadResult loadTransactionJson(std::string_view text);
// A patch that the program stored and makes again (MG-5404): one that names no rule keeps it unset, so it gives the result and,
// through transactionToJson, the bytes it had.
TxLoadResult loadRecordedTransactionJson(std::string_view text);
Json transactionToJson(const Transaction& tx);

struct ScoreDiff {
    std::vector<StableId> notesAdded, notesRemoved, notesModified;  // ascending ids
    std::size_t chordsBefore = 0, chordsAfter = 0;
    std::vector<std::size_t> chordsChanged;  // indices (over the longer list) whose chord differs
    std::vector<std::string> tracksChanged;   // tracks whose properties (not notes/controls) or controls differ, or added/removed
    std::vector<std::string> sectionsChanged; // labels
    std::vector<std::string> planPaths;       // changed plan JSON pointers (at most 1000)
    bool planPathsTruncated = false;
    bool empty() const;
};

ScoreDiff diffProjects(const Project& before, const Project& after);

// MG-1643 (AC-4): a new note a region replacement did not place because it overlaps a kept note of the same pitch on
// that track (MIDI cannot hold both). bar and beat are 1-based, as the person reads them (beat = the meter's
// denominator note value at that bar). Contract: specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2.
inline constexpr std::string_view kDroppedOverlapReason = "overlaps a kept note of the same pitch";
struct DroppedNote {
    std::string track;
    int bar = 0;
    int beat = 0;
    int pitch = 0;
    std::string reason;
    bool operator==(const DroppedNote&) const = default;
};

struct TxReceipt {
    bool ok = false;
    std::vector<Diagnostic> diagnostics;  // errors carry the failing operation path "/ops/<i>"
    std::string beforeRevision, afterRevision;
    ScoreDiff diff;
    std::optional<Project> undo;  // snapshot of the project before the transaction
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: what the guard repaired in the regenerated bars
    std::vector<gen::EngineSwap> engineSwaps;        // MG-4274: regenerated bars that another engine wrote, or that are silent
    // MG-1643: every new note a region replacement dropped for a same-pitch overlap, in operation order; empty in dry
    // runs and when the transaction fails. Not stored with the song; the music is unchanged by it.
    std::vector<DroppedNote> droppedOverlaps;
};

// All-or-nothing: on any error `p` is unchanged.
TxReceipt applyTransaction(Project& p, const Transaction& tx);
// Restores `applied.undo` when `p` is still at `applied.afterRevision`; otherwise mgl.tx.stale_revision and `p` unchanged.
TxReceipt undoTransaction(Project& p, const TxReceipt& applied);

}  // namespace mg::mgl
