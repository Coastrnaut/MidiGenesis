#pragma once
// MG-3834: a drum fill in the one bar before a section, previewed first. Qt-free, part of mg_core (module `arrange`).
// Contract: specs/3834-mg-3834-insert-fill-in-the-window/contracts/section-fill.md.
//
// previewSectionFill regenerates that bar of one drum part with the engine tr_drum_fill on a copy of the song (the song
// passed in never changes): only the part's unlocked notes that start in the bar are replaced, everything else and the
// part's engine name stay. commitSectionFill installs exactly the previewed song, and only on the song it was made for.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct SectionFillRequest {
    std::size_t section = 0;  // index in Composition::sections; the fill is the bar before it
    StableId track = 0;       // a track with the drums or percussion role
    std::uint64_t seed = 1;   // the variation; the same song and request give the same fill
};

struct SectionFillPreview {
    SectionFillRequest request;
    std::string baseFingerprint;  // tl::songFingerprint of the song it was made for
    Composition result;
    int bar = 0;                  // 1-based
    std::string section, part;    // names
    int added = 0, removed = 0;   // notes of the part
    int keptLocked = 0;           // locked notes of the bar, kept as they are
    std::string label() const;    // undo label: "Drum fill before chorus (bar 8)"
    std::string text() const;     // the lines shown before anything changes
};

std::vector<StableId> drumParts(const Composition& song);  // song order
StableId defaultDrumPart(const Composition& song);         // the first unlocked one, else the first, else 0

// Errors, in this order: fill.section, fill.no_bar_before, fill.no_drum_part, fill.not_drums, regen.locked (the part, or
// a section or region lock over any of the bar), the errors of edit::regenerateRegion, fill.unchanged.
Result<SectionFillPreview> previewSectionFill(const Composition& song, const SectionFillRequest& request);
// fill.stale_preview when the song is not the previewed one; `song` is unchanged on any error.
Status commitSectionFill(Composition& song, const SectionFillPreview& preview);

}  // namespace mg::arrange
