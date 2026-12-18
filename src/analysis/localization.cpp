// MG-272 metric localization (see localization.h). Each slice is a copy of the composition keeping only the
// slice's notes; the metric is recomputed with the unchanged registry computation (baseline via computeMetricsLegacyV1 since MG-3527,
// round-2 families via detail::computeFamilyMetrics). The typical value per kind is the median of the known slice
// values (robust to the outlier being searched for; Hampel 1974). Suggestions are advisory text. Qt-free.
#include "midigenesis/analysis/localization.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "metric_families.h"

namespace mg::analysis {

std::string sliceKindName(SliceKind k) {
    switch (k) {
        case SliceKind::Bar: return "bar";
        case SliceKind::Track: return "track";
        case SliceKind::Phrase: return "phrase";
    }
    return "bar";
}

namespace {
std::string fmt3(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

// The metric's value on composition `c` (registry definitions, unchanged).
MetricValue metricOn(const Composition& c, const MetricSpec& spec) {
    if (spec.baseline) {
        for (const auto& m : computeMetricsLegacyV1(c))
            if (m.id == spec.id) return {m.id, m.value, spec.units, m.value, m.confidence, m.unknown, m.explanation};
    } else {
        for (auto& v : detail::computeFamilyMetrics(c, spec.family))
            if (v.id == spec.id) return v;
    }
    return {spec.id, 0.0, spec.units, 0.0, 0.0, true, "unknown: not computed"};
}

template <class Keep>
Composition restricted(const Composition& c, Keep keep, std::vector<StableId>& ids) {
    Composition part = c;
    for (std::size_t ti = 0; ti < part.tracks.size(); ++ti) {
        std::vector<Note> kept;
        std::vector<const Note*> order;
        for (const auto& n : c.tracks[ti].notes) if (keep(ti, n)) order.push_back(&n);
        std::stable_sort(order.begin(), order.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        for (const Note* n : order) ids.push_back(n->id);
        for (const auto& n : c.tracks[ti].notes) if (keep(ti, n)) kept.push_back(n);
        part.tracks[ti].notes = std::move(kept);
    }
    return part;
}

std::optional<double> median(std::vector<double> v) {
    if (v.size() < 2) return std::nullopt;
    std::sort(v.begin(), v.end());
    std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}
}  // namespace

Result<MetricLocalization> localizeMetric(const Composition& c, const std::string& metricId, const LocalizationOptions& o) {
    using R = Result<MetricLocalization>;
    const MetricSpec* spec = findMetricSpec(metricId);
    if (!spec) return R::fail("localization.unknown_metric", "metric '" + metricId + "' is not registered");
    if (spec->family == "audio")
        return R::fail("localization.unsupported_family", "audio preview descriptors describe the whole render and are not localized by slicing notes");
    if (!(o.flagThreshold > 0.0) || o.kinds.empty()) return R::fail("localization.bad_options", "flagThreshold > 0 and at least one slice kind are required");
    auto want = [&](SliceKind k) { return std::find(o.kinds.begin(), o.kinds.end(), k) != o.kinds.end(); };

    MetricLocalization out;
    out.metricId = metricId;
    out.global = metricOn(c, *spec);
    out.note = "Slices recompute the unchanged metric on part of the notes; suggestions are advisory. Advisory only; nothing was changed.";

    auto addSlice = [&](SliceKind kind, int index, std::string label, int track, Tick a, Tick b, const Composition& part, std::vector<StableId> ids) {
        MetricSlice s;
        s.kind = kind;
        s.index = index;
        s.label = std::move(label);
        s.track = track;
        s.startTick = a;
        s.endTick = b;
        s.startBar = c.timeMap.tickToBar(a).bar;
        s.endBar = b > a ? c.timeMap.tickToBar(b - 1).bar + 1 : s.startBar + 1;
        auto v = metricOn(part, *spec);
        s.unknown = v.unknown;
        s.value = v.value;
        s.raw = v.raw;
        s.confidence = v.confidence;
        s.explanation = v.explanation;
        s.noteIds = std::move(ids);
        out.slices.push_back(std::move(s));
    };

    Tick lastOnset = -1;
    for (const auto& t : c.tracks) for (const auto& n : t.notes) lastOnset = std::max(lastOnset, n.start);

    if (want(SliceKind::Bar) && lastOnset >= 0) {
        const int lastBar = c.timeMap.tickToBar(lastOnset).bar;
        for (int b = 0; b <= lastBar; ++b) {
            const Tick a = c.timeMap.barToTick(b), e = c.timeMap.barToTick(b + 1);
            std::vector<StableId> ids;
            auto part = restricted(c, [&](std::size_t, const Note& n) { return n.start >= a && n.start < e; }, ids);
            addSlice(SliceKind::Bar, b, "bar " + std::to_string(b), -1, a, e, part, std::move(ids));
        }
    }
    if (want(SliceKind::Track)) {
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            const auto& t = c.tracks[ti];
            if (t.notes.empty()) continue;
            Tick a = t.notes.front().start, e = t.notes.front().end();
            for (const auto& n : t.notes) { a = std::min(a, n.start); e = std::max(e, n.end()); }
            std::vector<StableId> ids;
            auto part = restricted(c, [&](std::size_t k, const Note&) { return k == ti; }, ids);
            addSlice(SliceKind::Track, static_cast<int>(ti), t.name.empty() ? roleName(t.role) : t.name, static_cast<int>(ti), a, e, part, std::move(ids));
        }
    }
    if (want(SliceKind::Phrase)) {
        int index = 0;
        for (const auto& ph : detail::melodyPhrases(c)) {
            if (ph.empty()) continue;
            Tick a = ph.front().start, e = ph.front().end();
            for (const auto& n : ph) { a = std::min(a, n.start); e = std::max(e, n.end()); }
            std::vector<StableId> ids;
            auto part = restricted(c, [&](std::size_t, const Note& n) { return n.start >= a && n.start < e; }, ids);
            addSlice(SliceKind::Phrase, index, "phrase " + std::to_string(index), -1, a, e, part, std::move(ids));
            ++index;
        }
    }

    // typical value per kind and deviations
    for (SliceKind k : {SliceKind::Bar, SliceKind::Track, SliceKind::Phrase}) {
        std::vector<double> known;
        for (const auto& s : out.slices) if (s.kind == k && !s.unknown) known.push_back(s.value);
        auto typical = median(known);
        if (k == SliceKind::Bar) out.typicalBar = typical;
        if (k == SliceKind::Track) out.typicalTrack = typical;
        if (k == SliceKind::Phrase) out.typicalPhrase = typical;
        if (!typical) continue;
        for (auto& s : out.slices)
            if (s.kind == k && !s.unknown) s.deviation = s.value - *typical;
    }
    for (std::size_t i = 0; i < out.slices.size(); ++i) {
        const auto& s = out.slices[i];
        if (s.unknown || std::abs(s.deviation) < o.flagThreshold) continue;
        const double typical = s.value - s.deviation;
        FlaggedSlice f;
        f.slice = i;
        f.confidence = s.confidence * std::min(1.0, std::abs(s.deviation) / (2.0 * o.flagThreshold));
        std::string where = sliceKindName(s.kind) + " " + (s.kind == SliceKind::Track ? std::to_string(s.index) + " '" + s.label + "'" : std::to_string(s.index)) +
                            " (bars " + std::to_string(s.startBar) + "-" + std::to_string(s.endBar) + (s.track >= 0 ? ", track " + std::to_string(s.track) : "") + ")";
        std::string ids;
        for (StableId id : s.noteIds) ids += (ids.empty() ? "" : ",") + std::to_string(id);
        f.suggestion = where + ": " + metricId + " = " + fmt3(s.value) + " vs typical " + fmt3(typical) + " (higher means: " + spec->direction + "); review notes " +
                       (ids.empty() ? "(none)" : ids) + ". Advisory only; nothing was changed.";
        out.flagged.push_back(std::move(f));
    }
    std::stable_sort(out.flagged.begin(), out.flagged.end(), [&](const FlaggedSlice& x, const FlaggedSlice& y) {
        const auto& a = out.slices[x.slice];
        const auto& b = out.slices[y.slice];
        if (std::abs(a.deviation) != std::abs(b.deviation)) return std::abs(a.deviation) > std::abs(b.deviation);
        if (a.kind != b.kind) return int(a.kind) < int(b.kind);
        return a.index < b.index;
    });
    return out;
}

}  // namespace mg::analysis
