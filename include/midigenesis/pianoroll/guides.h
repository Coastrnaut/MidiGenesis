#pragma once
// Layered piano roll: scale and chord guides (MG-425). Qt-free, part of mg_core. Read-only over the song.
// Scale guides mark the rows of the key's scale (initial key, then each key change from its bar) with a dotted pattern
// and outline the tonic rows; chord guides mark the rows of each chord's pitch classes over the chord's span with a
// diagonal pattern and outline the root rows. Every mark carries a non-colour cue (pattern or outline) and every
// visible region a text label ("Key: C major", chord symbol), so nothing is encoded by colour alone. Guides are drawn
// right after the background rows (under grid lines and notes); labels go to the Label layer. Notes are never touched;
// with both guides off the draw list is unchanged.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

struct GuideSettings {
    bool scale = true;
    bool chord = true;
    bool any() const { return scale || chord; }
    bool operator==(const GuideSettings&) const = default;
};

enum class GuideKind : std::uint8_t { Scale, Chord };

struct GuideRegion {
    GuideKind kind = GuideKind::Scale;
    Tick start = 0, end = 0;          // [start, end); the last key region ends at kMaxTick
    std::vector<int> pitchClasses;    // sorted, distinct, 0..11 (empty for an unknown scale)
    int emphasis = -1;                // tonic (scale) or root (chord) pitch class; -1 none
    std::string label;                // "C major", chord symbol (or the root's name)
    bool known = true;                // false: unknown scale name
    bool operator==(const GuideRegion&) const = default;
};

// Scale regions (in time order) followed by chord regions (in time order). Key changes at the same bar: the later one
// wins. Chords: zero-length ones ignored; a later-starting chord ends the previous one; stored classes plus the root.
std::vector<GuideRegion> harmonyRegions(const Composition& song);

// Guide commands for the viewport: Background-layer rect batches (clipped to the view; Dots for scale, Diagonal for
// chords, Thick-outline batches for tonic/root rows) and Label-layer text batches. Empty when nothing is enabled.
DrawList guideLayer(const std::vector<GuideRegion>& regions, const GuideSettings& settings, const Viewport& vp,
                    const RenderTheme& theme);
// `base` with the guide layer inserted (rects after the base's Background batches, texts last). Identical to `base`
// when `guides` has no batches.
DrawList withGuides(const DrawList& base, const DrawList& guides);

// "Guides: key C major; chord Dm7 (C D F A)." / "Guides: key C major." / "Guides off." at tick `at`.
std::string describeGuides(const std::vector<GuideRegion>& regions, const GuideSettings& settings, Tick at);

}  // namespace mg::roll
