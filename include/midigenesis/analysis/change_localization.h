#pragma once
// MG-2416 (extends MG-272): where did a change between two versions of a song land? The changed bars and notes, one
// registered symbolic metric per bar before and after (MG-272 bar slices, the unchanged registry computation), the
// changed passages ranked by size, the difference regions, and the status of each MG-272 flagged slice (stable, changed,
// new, gone). Also the opt-in voice-rank limits of the MG-687 motif search report. Read-only: the inputs, song-level
// metric values, metric definitions, the registry, stored scores and the CHART are unchanged; no registry row is added.
// Bars are 0-based, as MG-272 slices number them. Contract: specs/2416-mg-2416-extends-mg-272-metric-localization/
// contracts/change-report.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct BarChange {
    int bar = 0;
    int added = 0, removed = 0, modified = 0;
    std::vector<StableId> noteIds;  // the after version's notes starting in the bar
    std::optional<double> before, after, change;
    std::string unknownReason;  // when before or after is unknown
};

struct DifferenceRegion {
    int startBar = 0, endBar = 0;  // [startBar, endBar)
    double maxAbsChange = 0.0;
};

struct FindingStatus {
    std::string kind;  // bar, track, phrase
    int index = 0;
    std::string status;  // stable, changed, new, gone
    std::optional<double> beforeValue, afterValue;
};

struct ChangeLocalization {
    std::string metricId;
    double threshold = 0.15;
    std::vector<int> changedBars;              // sorted
    std::vector<BarChange> bars;               // every bar of either version, in bar order
    std::vector<std::size_t> ranked;           // indices into bars: |change| desc, then bar asc; unknown never ranked
    std::vector<DifferenceRegion> regions;     // bars with |change| >= threshold, consecutive ones merged
    std::vector<FindingStatus> findings;       // flagged slices of either version
};

// Errors: localization.unknown_metric, localization.unsupported_family, localization.bad_options (threshold <= 0).
Result<ChangeLocalization> localizeChange(const Composition& before, const Composition& after, const std::string& metricId,
                                          const LocalizationOptions& options = {});
Json changeLocalizationJson(const ChangeLocalization& r);

struct MotifSearchTrackLimit {
    int trackIndex = 0;
    int skipped = 0;  // distinct pitches at one onset beyond the 8 top and 8 bottom voices
};

struct MotifSearchLimits {
    int voiceRankLimit = kMaxVoiceRanks;
    int onsetToleranceTicks = 0;
    bool limitReached = false;
    std::vector<MotifSearchTrackLimit> skippedRanks;  // every pitched track the search reads
};

MotifSearchLimits motifSearchLimits(const Composition& song, const MotifSearchReport& report);
// The MG-687 report (motifSearchReportJson, unchanged) plus `limits` only when includeLimits is set.
Json motifSearchReportJson(const Composition& song, const MotifSearchReport& report, bool includeLimits, const DevelopmentOptions& options = {});

}  // namespace mg::analysis
