#pragma once
// MG-2531 (extends MG-487 payload inspector): the bars a scoped payload (MG-488 context) does not carry, for the preview.
// Rows name the song's bars outside the selection, the selected private tracks and the private regions of the selected
// tracks (clipped to the selection, merged per track), 1-based and inclusive, with the track reference the context
// uses; one plain text line sums them up. checkExcludedBars cross-checks a listing against the context bytes so the
// preview cannot name a sent bar as withheld or leave a withheld range out. Rows hold bar numbers and track references
// only, never notes or metadata. Qt-free; sends nothing, reads no key, changes no context byte.
#include <string>
#include <vector>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

struct ExcludedBarRow {
    std::string reason;  // outside_selection | private_track | private_region
    std::string track;   // the context's track reference; empty for outside_selection
    int firstBar = 1;    // 1-based
    int lastBar = 1;     // 1-based, inclusive
};

struct ExcludedBarListing {
    std::vector<ExcludedBarRow> rows;  // outside_selection by first bar, then private_track, then private_region
    std::string text;                  // one plain line for the preview
};

// Codes: the scope errors of buildScopedContext (context.empty_selection, context.unknown_track, context.bad_range,
// context.bad_limits).
Result<ExcludedBarListing> excludedBars(const Composition& c, const ContextScope& scope, const PrivacyPolicy& policy);

// firstSentBar/lastSentBar: the 1-based selected range (used when nothing is excluded).
std::string excludedBarsText(const std::vector<ExcludedBarRow>& rows, int firstSentBar, int lastSentBar);

// Codes: excluded.row (out of bounds or unknown reason), excluded.range (outside-selection rows differ from the song's
// bars outside context.scope), excluded.sent_bar (a listed bar holds a note of the listed track in the context; any
// track for outside-selection rows).
Status checkExcludedBars(const ExcludedBarListing& listing, const Json& context, int songBars);

}  // namespace mg::ai
