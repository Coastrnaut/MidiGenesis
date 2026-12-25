// MG-2416: see include/midigenesis/analysis/change_localization.h.
#include "midigenesis/analysis/change_localization.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

namespace mg::analysis {

namespace {

struct Placed {
    std::int64_t trackId;
    const Note* note;
};

std::vector<Placed> allNotes(const Composition& c) {
    std::vector<Placed> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.push_back({static_cast<std::int64_t>(t.id), &n});
    return out;
}

using ContentKey = std::tuple<std::int64_t, Tick, int, Tick>;  // track id, onset, pitch, duration

bool sameNote(const Note& a, const Note& b) { return a.pitch == b.pitch && a.start == b.start && a.duration == b.duration && a.velocity == b.velocity; }

// The first bar from which the meter maps differ (every bar from there counts as changed), or -1.
int firstMeterDifference(const Composition& a, const Composition& b) {
    const auto& ma = a.timeMap.meters();
    const auto& mb = b.timeMap.meters();
    const std::size_t n = std::min(ma.size(), mb.size());
    for (std::size_t i = 0; i < n; ++i)
        if (ma[i].bar != mb[i].bar || ma[i].numerator != mb[i].numerator || ma[i].denominator != mb[i].denominator) return std::min(ma[i].bar, mb[i].bar);
    if (ma.size() != mb.size()) return ma.size() > n ? ma[n].bar : mb[n].bar;
    return -1;
}

const MetricSlice* sliceOf(const MetricLocalization& l, SliceKind k, int index) {
    for (const auto& s : l.slices)
        if (s.kind == k && s.index == index) return &s;
    return nullptr;
}

}  // namespace

Result<ChangeLocalization> localizeChange(const Composition& before, const Composition& after, const std::string& metricId,
                                          const LocalizationOptions& options) {
    using R = Result<ChangeLocalization>;
    if (!(options.flagThreshold > 0)) return R::fail("localization.bad_options", "the threshold must be above 0");
    auto lb = localizeMetric(before, metricId, options);
    if (!lb) return R(lb.error());
    auto la = localizeMetric(after, metricId, options);
    if (!la) return R(la.error());

    ChangeLocalization out;
    out.metricId = metricId;
    out.threshold = options.flagThreshold;

    // Note matching: the stable id first, then (track id, onset, pitch, duration).
    const auto nb = allNotes(before), na = allNotes(after);
    std::map<StableId, const Placed*> byIdBefore;
    std::multimap<ContentKey, const Placed*> byContentBefore;
    for (const auto& p : nb) {
        if (p.note->id != 0) byIdBefore[p.note->id] = &p;
        byContentBefore.insert({{p.trackId, p.note->start, p.note->pitch, p.note->duration}, &p});
    }
    std::set<const Placed*> matched;
    std::map<int, BarChange> bars;
    auto barOf = [](const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar; };
    for (const auto& p : na) {
        const Placed* m = nullptr;
        if (p.note->id != 0) {
            const auto it = byIdBefore.find(p.note->id);
            if (it != byIdBefore.end() && it->second->trackId == p.trackId && !matched.count(it->second)) m = it->second;
        }
        if (!m) {
            auto [lo, hi] = byContentBefore.equal_range({p.trackId, p.note->start, p.note->pitch, p.note->duration});
            for (auto it = lo; it != hi && !m; ++it)
                if (!matched.count(it->second)) m = it->second;
        }
        if (!m) {
            ++bars[barOf(after, p.note->start)].added;
            continue;
        }
        matched.insert(m);
        if (!sameNote(*m->note, *p.note)) {
            ++bars[barOf(after, p.note->start)].modified;
            const int was = barOf(before, m->note->start);
            if (was != barOf(after, p.note->start)) ++bars[was].modified;  // a move touches both bars
        }
    }
    for (const auto& p : nb)
        if (!matched.count(&p)) ++bars[barOf(before, p.note->start)].removed;

    // Every bar of either version (MG-272 bar slices), plus bars where only notes changed.
    std::set<int> allBars;
    for (const auto* l : {&lb.value(), &la.value()})
        for (const auto& s : l->slices)
            if (s.kind == SliceKind::Bar) allBars.insert(s.index);
    for (const auto& [b, _] : bars) allBars.insert(b);
    const int meterFrom = firstMeterDifference(before, after);
    std::set<int> changed;
    for (const auto& [b, ch] : bars)
        if (ch.added + ch.removed + ch.modified > 0) changed.insert(b);
    if (meterFrom >= 0)
        for (int b : allBars)
            if (b >= meterFrom) changed.insert(b);
    out.changedBars.assign(changed.begin(), changed.end());

    for (int b : allBars) {
        BarChange row = bars.count(b) ? bars[b] : BarChange{};
        row.bar = b;
        const auto* sb = sliceOf(lb.value(), SliceKind::Bar, b);
        const auto* sa = sliceOf(la.value(), SliceKind::Bar, b);
        if (sa) row.noteIds = sa->noteIds;
        if (sb && !sb->unknown) row.before = sb->value;
        if (sa && !sa->unknown) row.after = sa->value;
        if (row.before && row.after) row.change = *row.after - *row.before;
        else row.unknownReason = !sb || !sa ? "the bar is in one version only" : (sb->unknown ? sb->explanation : sa->explanation);
        out.bars.push_back(std::move(row));
    }

    for (std::size_t i = 0; i < out.bars.size(); ++i)
        if (out.bars[i].change) out.ranked.push_back(i);
    std::stable_sort(out.ranked.begin(), out.ranked.end(), [&](std::size_t x, std::size_t y) {
        const double ax = std::fabs(*out.bars[x].change), ay = std::fabs(*out.bars[y].change);
        if (ax != ay) return ax > ay;
        return out.bars[x].bar < out.bars[y].bar;
    });

    for (const auto& row : out.bars) {
        if (!row.change || std::fabs(*row.change) < out.threshold) continue;
        if (!out.regions.empty() && out.regions.back().endBar == row.bar) {
            out.regions.back().endBar = row.bar + 1;
            out.regions.back().maxAbsChange = std::max(out.regions.back().maxAbsChange, std::fabs(*row.change));
        } else {
            out.regions.push_back({row.bar, row.bar + 1, std::fabs(*row.change)});
        }
    }

    // Flagged slices of either version, paired by (kind, index).
    std::map<std::pair<int, int>, std::pair<const MetricSlice*, const MetricSlice*>> flagged;
    for (const auto& f : lb->flagged) {
        const auto& s = lb->slices[f.slice];
        flagged[{static_cast<int>(s.kind), s.index}].first = &s;
    }
    for (const auto& f : la->flagged) {
        const auto& s = la->slices[f.slice];
        flagged[{static_cast<int>(s.kind), s.index}].second = &s;
    }
    for (const auto& [key, pair] : flagged) {
        const auto [sb, sa] = pair;
        FindingStatus f;
        f.kind = sliceKindName(static_cast<SliceKind>(key.first));
        f.index = key.second;
        if (sb && !sb->unknown) f.beforeValue = sb->value;
        if (sa && !sa->unknown) f.afterValue = sa->value;
        if (sb && sa) {
            bool outside = true;
            for (int b : out.changedBars) outside = outside && (b < sa->startBar || b >= sa->endBar) && (b < sb->startBar || b >= sb->endBar);
            const bool same = std::fabs(sb->value - sa->value) <= 1e-9 && std::fabs(sb->deviation - sa->deviation) <= 1e-9 && sb->noteIds == sa->noteIds;
            f.status = outside && same ? "stable" : "changed";
        } else {
            f.status = sa ? "new" : "gone";
        }
        out.findings.push_back(std::move(f));
    }
    return out;
}

Json changeLocalizationJson(const ChangeLocalization& r) {
    auto num = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    Json j = Json::object();
    j["metric"] = Json(r.metricId);
    j["threshold"] = Json(r.threshold);
    Json changed = Json::array();
    for (int b : r.changedBars) changed.push(Json(b));
    j["changedBars"] = changed;
    Json bars = Json::array();
    for (const auto& b : r.bars) {
        Json o = Json::object();
        o["bar"] = Json(b.bar);
        o["added"] = Json(b.added);
        o["removed"] = Json(b.removed);
        o["modified"] = Json(b.modified);
        o["before"] = num(b.before);
        o["after"] = num(b.after);
        o["change"] = num(b.change);
        if (!b.unknownReason.empty()) o["unknownReason"] = Json(b.unknownReason);
        Json ids = Json::array();
        for (StableId id : b.noteIds) ids.push(Json(static_cast<std::uint64_t>(id)));
        o["noteIds"] = ids;
        bars.push(o);
    }
    j["bars"] = bars;
    Json ranked = Json::array();
    for (std::size_t i : r.ranked) ranked.push(Json(r.bars[i].bar));
    j["ranked"] = ranked;
    Json regions = Json::array();
    for (const auto& g : r.regions) {
        Json o = Json::object();
        o["startBar"] = Json(g.startBar);
        o["endBar"] = Json(g.endBar);
        o["maxAbsChange"] = Json(g.maxAbsChange);
        regions.push(o);
    }
    j["regions"] = regions;
    Json findings = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["kind"] = Json(f.kind);
        o["index"] = Json(f.index);
        o["status"] = Json(f.status);
        o["beforeValue"] = num(f.beforeValue);
        o["afterValue"] = num(f.afterValue);
        findings.push(o);
    }
    j["findings"] = findings;
    return j;
}

MotifSearchLimits motifSearchLimits(const Composition& song, const MotifSearchReport& report) {
    MotifSearchLimits out;
    out.onsetToleranceTicks = report.onsetToleranceTicks;
    std::set<int> searched;
    for (const auto& v : report.voices) searched.insert(v.trackIndex);
    for (int ti : searched) {
        std::map<Tick, std::set<int>> pitches;
        for (const auto& n : song.tracks[static_cast<std::size_t>(ti)].notes) pitches[n.start].insert(n.pitch);
        int most = 0;
        for (const auto& [t, p] : pitches) most = std::max(most, static_cast<int>(p.size()));
        const int skipped = std::max(0, most - 2 * kMaxVoiceRanks);
        out.skippedRanks.push_back({ti, skipped});
        out.limitReached = out.limitReached || skipped > 0;
    }
    return out;
}

Json motifSearchReportJson(const Composition& song, const MotifSearchReport& report, bool includeLimits, const DevelopmentOptions& options) {
    Json j = motifSearchReportJson(report, options);
    if (!includeLimits) return j;
    const auto l = motifSearchLimits(song, report);
    Json o = Json::object();
    o["voiceRankLimit"] = Json(l.voiceRankLimit);
    o["onsetToleranceTicks"] = Json(l.onsetToleranceTicks);
    o["limitReached"] = Json(l.limitReached);
    Json skipped = Json::array();
    for (const auto& s : l.skippedRanks) {
        Json e = Json::object();
        e["trackIndex"] = Json(s.trackIndex);
        e["skipped"] = Json(s.skipped);
        skipped.push(e);
    }
    o["skippedRanks"] = skipped;
    j["limits"] = o;
    return j;
}

}  // namespace mg::analysis
