#pragma once
// MG-1608 exact preview apply (contract: specs/1608-mg-1608-song-workspace-musician-create-part-1-of-2/contracts/
// preview-apply.md). Writes a stored MG-256 strategy preview into a song with the preview's own pipeline result (the
// strategy is never run again) and refuses when the notes written would differ from the notes previewed: a note dropped
// outside the region, a note shortened at the region end, or any other difference in start, duration, pitch or velocity.
// On a refusal the song is unchanged. Part of mg_core: no Qt, no network.
#include <cstddef>

#include "midigenesis/core/result.h"
#include "midigenesis/generators/strategy_browser.h"

namespace mg::gen {

struct PreviewApplyReport {
    ApplyReport apply;      // the pipeline apply report of the single output
    StableId track = 0;     // the track written
    std::size_t notes = 0;  // notes written (== preview.notes.size())
};

// `target` != 0 writes to that track instead of the preview's output track. Errors: preview.differs (message gives how
// many of the previewed notes would be dropped, shortened or changed) and the pipeline apply errors (pipeline.*).
Result<PreviewApplyReport> applyPreviewExact(Composition& song, const StrategyPreview& preview, StableId target = 0);

}  // namespace mg::gen
