// MG-1233 groove descriptors with a shuffled-pairing baseline (see groove_baseline.h).
#include "midigenesis/analysis/groove_baseline.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <utility>

#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

bool hasPlayedNote(const Track& t) {
    return std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.duration > 0; });
}

std::size_t partCount(const Composition& c) {
    return static_cast<std::size_t>(std::count_if(c.tracks.begin(), c.tracks.end(), hasPlayedNote));
}

int lastOnsetBar(const Composition& c) {
    Tick last = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) last = std::max(last, n.start);
    return c.timeMap.tickToBar(last).bar;
}

// Moves the notes of one part: whole bars trade places with bars of the same meter, and the content of each bar is
// rotated inside the bar by whole sixteenths.
void shufflePart(Track& part, const TimeMap& time, int bars, RandomStream& random) {
    std::map<std::pair<int, int>, std::vector<int>> barsOfMeter;  // numerator, denominator -> bars
    for (int b = 0; b < bars; ++b) {
        const MeterChange m = time.meterAtBar(b);
        barsOfMeter[{m.numerator, m.denominator}].push_back(b);
    }
    std::vector<int> newBar(static_cast<std::size_t>(bars));
    for (const auto& entry : barsOfMeter) {
        const std::vector<int>& places = entry.second;
        std::vector<int> drawn = places;
        random.shuffle(drawn);
        for (std::size_t i = 0; i < places.size(); ++i) newBar[static_cast<std::size_t>(places[i])] = drawn[i];
    }
    const Tick sixteenth = std::max<Tick>(1, time.ppq() / 4);
    std::vector<Tick> rotation(static_cast<std::size_t>(bars));
    for (int b = 0; b < bars; ++b) {
        const Tick steps = std::max<Tick>(1, time.ticksPerBar(b) / sixteenth);
        rotation[static_cast<std::size_t>(b)] = static_cast<Tick>(random.below(static_cast<std::uint64_t>(steps))) * sixteenth;
    }
    for (auto& n : part.notes) {
        if (n.duration <= 0) continue;
        const BarPosition at = time.tickToBar(n.start);
        const std::size_t bar = static_cast<std::size_t>(at.bar);
        n.start = time.barToTick(newBar[bar]) + (at.tickInBar + rotation[bar]) % time.ticksPerBar(at.bar);
    }
    std::stable_sort(part.notes.begin(), part.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
}

// The smallest draw with at least `share` of the draws at or below it. `sorted` is not empty.
double nearestRank(const std::vector<double>& sorted, int perMille) {
    const std::size_t rank = (sorted.size() * static_cast<std::size_t>(perMille) + 999) / 1000;
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

ShuffledBaseline summarise(std::vector<double> draws, double value) {
    std::sort(draws.begin(), draws.end());
    ShuffledBaseline b;
    b.drawsCounted = static_cast<int>(draws.size());
    const double count = static_cast<double>(draws.size());
    double sum = 0.0;
    for (double d : draws) sum += d;
    b.mean = sum / count;
    b.low = nearestRank(draws, 25);
    b.high = nearestRank(draws, 975);
    b.shareAtOrAbove = static_cast<double>(std::count_if(draws.begin(), draws.end(), [value](double d) { return d >= value; })) / count;
    return b;
}

}  // namespace

Composition shuffledPairing(const Composition& c, std::uint64_t seed, int draw) {
    Composition shuffled = c;
    RandomStream random = RandomStream(seed).substream("draw-" + std::to_string(draw));
    const int bars = lastOnsetBar(c) + 1;
    bool first = true;
    for (auto& t : shuffled.tracks) {
        if (!hasPlayedNote(t)) continue;
        if (!first) shufflePart(t, c.timeMap, bars, random);
        first = false;
    }
    return shuffled;
}

GrooveBaselineReport grooveBaseline(const Composition& c, const GrooveBaselineOptions& options) {
    GrooveBaselineReport report;
    report.options = options;
    const RhythmSettings settings = rhythmSettingsFrom(c);
    const auto observed = computeGrooveDescriptors(c, settings);
    const bool paired = partCount(c) >= 2;
    std::vector<std::vector<double>> draws(observed.size());
    const bool anyKnown = std::any_of(observed.begin(), observed.end(), [](const MetricValue& v) { return !v.unknown; });
    for (int d = 0; paired && anyKnown && d < options.shuffles; ++d) {
        const auto values = computeGrooveDescriptors(shuffledPairing(c, options.seed, d), settings);
        for (std::size_t i = 0; i < values.size() && i < draws.size(); ++i)
            if (!values[i].unknown) draws[i].push_back(values[i].value);
    }
    const std::string style = styleFrom(c);
    for (std::size_t i = 0; i < observed.size(); ++i) {
        GrooveBaselineEntry e;
        e.metric = observed[i];
        if (const MetricSpec* spec = findMetricSpec(e.metric.id)) e.direction = spec->direction;
        if (!paired) e.baselineReason = "fewer than two parts with notes, nothing to pair";
        else if (e.metric.unknown) e.baselineReason = "the value is unknown";
        else if (draws[i].empty()) e.baselineReason = "no shuffle gave a value";
        else e.baseline = summarise(std::move(draws[i]), e.metric.value);
        if (style.empty()) e.referenceReason = "the song declares no analysis style";
        else if (const auto target = findStyleTarget(style, e.metric.id)) e.reference = GrooveReference{*target, interpretMetric(e.metric, style)};
        else e.referenceReason = "no documented range for style '" + style + "'";
        report.entries.push_back(std::move(e));
    }
    return report;
}

Json grooveBaselineJson(const GrooveBaselineReport& report) {
    Json j = Json::object();
    j["schema"] = kGrooveBaselineSchema;
    j["null_model"] =
        "shuffled pairing: the first part is kept; in every other part each bar gets the content of a random bar of the same meter, rotated "
        "inside the bar by a random number of sixteenths";
    j["shuffles"] = Json(report.options.shuffles);
    j["seed"] = Json(report.options.seed);
    Json entries = Json::array();
    for (const auto& e : report.entries) {
        Json o = Json::object();
        o["id"] = e.metric.id;
        o["value"] = e.metric.unknown ? Json() : Json(e.metric.value);
        o["raw"] = e.metric.unknown ? Json() : Json(e.metric.raw);
        if (e.metric.unknown) o["value_reason"] = e.metric.explanation;
        o["direction"] = e.direction;
        o["shuffled_baseline"] = Json();
        if (e.baseline) {
            Json b = Json::object();
            b["mean"] = Json(e.baseline->mean);
            b["low"] = Json(e.baseline->low);
            b["high"] = Json(e.baseline->high);
            b["share_at_or_above"] = Json(e.baseline->shareAtOrAbove);
            b["draws_counted"] = Json(e.baseline->drawsCounted);
            o["shuffled_baseline"] = b;
        } else {
            o["baseline_reason"] = e.baselineReason;
        }
        o["reference"] = Json();
        if (e.reference) {
            Json r = Json::object();
            r["style"] = e.reference->target.style;
            r["low"] = Json(e.reference->target.low);
            r["high"] = Json(e.reference->target.high);
            r["fit"] = targetFitName(e.reference->fit);
            r["basis"] = e.reference->target.rationale;
            o["reference"] = r;
        } else {
            o["reference_note"] = e.referenceReason;
        }
        entries.push(o);
    }
    j["descriptors"] = entries;
    j["note"] = "coordination between parts against chance, not groove quality";
    return j;
}

}  // namespace mg::analysis
