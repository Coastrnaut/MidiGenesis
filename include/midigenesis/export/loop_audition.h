#pragma once
// MG-1427: a loop of selected bars rendered to one audio buffer: the lead-in once, then the bars again and again, if
// wanted shifted by some semitones. Contract:
// specs/1427-mg-1427-audio-render-and-preview-musician-interact-part-1-of-2/contracts/loop-audition.md. The song is only
// read. Part of mg_core: no Qt, no network, no audio device.
#include <vector>

#include "midigenesis/core/loop_region.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

struct LoopAudition {
    audio::Buffer audio;
    std::vector<transport::LoopPass> passes;
};

// Renders the passes of `region` end to end at the exact times of the song's tempo map. Each pass starts silent: it
// plays the notes that start inside it and is cut at its end. Errors: those of planLoopPasses and transposedAudition,
// audio.bad_rate, audio.too_long (all passes together last longer than options.maxSeconds).
Result<LoopAudition> renderLoopAudition(const Composition& song, const transport::LoopRegion& region, int passes, int semitones = 0,
                                        const audio::RenderOptions& options = {});

}  // namespace mg::exporter
