#pragma once
// MG-272 metric localization: recompute one registered symbolic metric on bar, track and phrase slices of a
// composition (copies holding only the slice's notes; everything else unchanged), compare each slice with the
// median of its kind, flag and rank outlying slices and attach supporting note ids, a confidence and an advisory
// diagnostic suggestion. Metric definitions are unchanged; the input is never modified; suggestions are never
// applied. Audio preview descriptors (MG-269) describe whole renders and are not localized. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

enum class SliceKind { Bar, Track, Phrase };
std::string sliceKindName(SliceKind k);  // "bar", "track", "phrase"

struct MetricSlice {
    SliceKind kind = SliceKind::Bar;
    int index = 0;            // bar number, track index or phrase number
    std::string label;        // "bar 5", track name, "phrase 2"
    int startBar = 0;
    int endBar = 0;           // exclusive
    Tick startTick = 0;
    Tick endTick = 0;
    int track = -1;           // track index for track slices, else -1
    bool unknown = true;
    double value = 0.0;       // normalized 0..1
    double raw = 0.0;
    double confidence = 0.0;
    std::string explanation;
    double deviation = 0.0;   // value - typical value of its kind (0 when unknown or no typical value)
    std::vector<StableId> noteIds;  // track order, then onset order
};

struct LocalizationOptions {
    std::vector<SliceKind> kinds = {SliceKind::Bar, SliceKind::Track, SliceKind::Phrase};
    double flagThreshold = 0.15;  // |deviation| on the normalized scale
};

struct FlaggedSlice {
    std::size_t slice = 0;    // index into MetricLocalization::slices
    double confidence = 0.0;  // slice confidence x min(1, |deviation| / (2 x threshold))
    std::string suggestion;   // advisory text; nothing is changed
};

struct MetricLocalization {
    std::string metricId;
    MetricValue global;                      // registry value of the whole piece
    std::optional<double> typicalBar, typicalTrack, typicalPhrase;  // median of known slice values (>= 2 slices)
    std::vector<MetricSlice> slices;         // kind order (bar, track, phrase), then index
    std::vector<FlaggedSlice> flagged;       // ranked by |deviation| desc, then kind, then index
    std::string note;
};

// Errors: localization.unknown_metric, localization.unsupported_family, localization.bad_options.
Result<MetricLocalization> localizeMetric(const Composition& c, const std::string& metricId, const LocalizationOptions& o = {});

}  // namespace mg::analysis
