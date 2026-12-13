#pragma once
// MG-437 section editing: move, duplicate, resize, split and (MG-1160) delete sections with an explicit note and harmony policy.
// Qt-free, part of mg_core (module `arrange`). Contract: specs/437-mg-437-section-editing/contracts/section-edit.md.
//
// Every edit is a pure function of one song snapshot: previewSectionEdit() computes the resulting song and a summary
// without touching the input; commitSectionEdit() refuses a changed song (fingerprint mismatch, section.stale_preview)
// and otherwise replaces the song with exactly the previewed result. Studio commits go through
// StudioDocument::apply as one undo step; the MG-327 workspace bridge calls the same commit inside one revision
// transaction. The MG-432 timeline stays a read model rebuilt from the song afterwards.
//
// Ownership is by onset bar: a note, controller event, chord or key change belongs to the section whose bars contain
// its start. Sections are addressed by their index in Composition::sections and must not overlap; the result lists
// sections in start-bar order. Bars from the first affected bar to the end of the song must all have one length
// (section.meter_varies otherwise); tempo changes keep their absolute ticks (a notice says so).
//
// Delete removes the section, its bars and what starts in them; later material, tempo, metre and key changes move earlier.
// The last tempo, metre, key and track setting made inside the bars moves to the cut when later music relies on it.
// Contract: specs/1160-mg-1160-undoable-section-duplicate-move-delete/contracts/section-delete.md.
//
// Locks fail closed (section.locked, song unchanged): a locked section whose bars change, a locked note or chord that
// moves, shortens or disappears, and any added, removed, moved or shortened note or controller event on a locked track.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

enum class SectionOp : std::uint8_t { Move, Duplicate, Resize, Split, Delete };
// FollowSection: the material owned by the edited bars travels/copies/shrinks with them.
// StayInPlace: the material is byte-identical afterwards; only the section markers change.
enum class ContentPolicy : std::uint8_t { FollowSection, StayInPlace };

std::string_view sectionOpName(SectionOp op);          // "move", "duplicate", "resize", "split", "delete"
std::string_view contentPolicyName(ContentPolicy p);   // "follow", "stay"

struct SectionEditRequest {
    SectionOp op = SectionOp::Move;
    std::size_t section = 0;  // index in Composition::sections
    // Move: destination section index (the section moves before it), or sections.size() = after the last section.
    // Resize: new length in bars (>= 1). Split: offset in bars (1..bars-1). Duplicate, Delete: unused.
    int value = 0;
    // Delete accepts only FollowSection for both (section.bad_policy).
    ContentPolicy notes = ContentPolicy::FollowSection;    // notes and controller events
    ContentPolicy harmony = ContentPolicy::FollowSection;  // chords and key changes
};

struct SectionEditSummary {
    int notesMoved = 0, notesCopied = 0, notesRemoved = 0, notesShortened = 0;
    int controlsMoved = 0, controlsCopied = 0, controlsRemoved = 0;
    int chordsMoved = 0, chordsCopied = 0, chordsRemoved = 0, chordsShortened = 0;
    int keyChangesMoved = 0, keyChangesCopied = 0, keyChangesRemoved = 0;
    std::vector<std::string> sectionsBefore;  // "<label>: bars a-b" (1-based, inclusive), start-bar order
    std::vector<std::string> sectionsAfter;
    std::vector<std::string> notices;         // e.g. tempo changes that stay in place
};

struct SectionEditPreview {
    std::string baseFingerprint;  // tl::songFingerprint of the input song
    Composition result;
    SectionEditSummary summary;
    std::string label;            // undo label, e.g. "Move section 'bridge' before 'chorus'"
    std::string text() const;     // readable multi-line summary for the panel and screen readers
};

inline constexpr std::size_t kMaxLockedItemsListed = 20;

// Errors: section.bad_index, section.bad_target, section.bad_size, section.bad_split, section.overlap,
// section.meter_varies, section.last_section, section.bad_policy, section.locked (message lists up to 20 locked items, then a count).
Result<SectionEditPreview> previewSectionEdit(const Composition& song, const SectionEditRequest& r);
// section.stale_preview when tl::songFingerprint(song) != expectedFingerprint; otherwise the preview's errors. On any
// error `song` is unchanged; on success it equals previewSectionEdit(song, r)->result.
Status commitSectionEdit(Composition& song, const SectionEditRequest& r, const std::string& expectedFingerprint);
std::string sectionEditLabel(const Composition& song, const SectionEditRequest& r);

}  // namespace mg::arrange
