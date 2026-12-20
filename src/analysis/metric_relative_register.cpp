// MG-1485 relative_register family: the register metrics of pitch.register_shift_jsd and texture.register_occupancy
// with octave bands counted from the song's lowest pitched note L, so a transposition inside the MIDI range moves L and
// every note by the same k and leaves every band unchanged (research ruling MG-1485, 2026-12-19). The old ids, their
// values and relation rows are unchanged; these ids are catalogue descriptors only (no CHART family, lock rule or
// composite weight reads them). The invariance is proven by core.relative_register_metamorphic.
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "metric_families.h"
#include "metric_research.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {

const char* kSource = "original implementation; octave bands counted from the song's lowest pitched note (research ruling MG-1485, 2026-12-19)";
const char* kL = "L = lowest pitch of the song's pitched notes (role not drums/percussion, duration > 0); relative band = (pitch - L) div 12";

MetricSpec rrSpec(std::string id, MetricCategory cat, std::string formula, std::string units, std::string direction, double lo, double hi,
                  std::string scope, std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = cat;
    s.family = "relative_register";
    s.version = 1;
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/analysis/research_metrics_check.cpp cases relative_register_known and relative_register_metamorphic";
    s.source = kSource;
    return s;
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    return buf;
}

}  // namespace

namespace detail {

std::vector<MetricSpec> relativeRegisterSpecs() {
    const std::string scope = "; invariant under transposition within the MIDI range, pitched lanes only (core.relative_register_metamorphic)";
    return {
        rrSpec("pitch.relative_register_shift_jsd", MetricCategory::Melody,
               std::string(kL) + "; per section, duration-weighted histogram of relative bands of pitched notes starting in it; raw = mean Jensen-Shannon divergence (log2, 0..1) between consecutive sections that contain pitched notes; normalized = raw" + scope,
               "JS divergence (bits, 0..1)", "larger register change between consecutive sections, measured from the song's lowest note", 0.0, 0.3, "section",
               "min(1, compared section pairs / 6)", "fewer than two sections containing pitched notes", "shared-input: pitch.register_shift_jsd"),
        rrSpec("texture.relative_register_occupancy", MetricCategory::Arrangement,
               std::string(kL) + "; pitched notes sound on [start, start + duration); segments between consecutive note boundaries; o = distinct relative bands sounding; active time T = total length of segments with a sounding note; raw = sum(o x length) / T; normalized = (raw - 1) / 4 clamped" + scope,
               "octave bands", "more octave registers, counted from the song's lowest note, sound at the same time", 0.0, 0.75, "song (pitched tracks, sounding time)",
               "min(1, pitched notes / 64)", "no pitched note", "shared-input: texture.register_occupancy"),
    };
}

std::vector<MetricValue> computeRelativeRegisterMetrics(const Composition& c) {
    if (core::guardMetricFamily("relative_register")) return {};  // MG-1146: a denied family is never computed in a GEN tool call
    const auto specs = relativeRegisterSpecs();
    std::vector<const Note*> notes;
    for (const auto& t : c.tracks)
        if (isPitched(t))
            for (const auto& n : t.notes)
                if (n.duration > 0 && n.pitch >= 0 && n.pitch <= 127) notes.push_back(&n);
    std::vector<MetricValue> out;
    if (notes.empty()) {
        out.push_back(unknownValue(specs[0], "fewer than two sections contain pitched notes"));
        out.push_back(unknownValue(specs[1], "no pitched note"));
        return out;
    }
    int low = 127;
    for (auto* n : notes) low = std::min(low, n->pitch);
    const auto band = [low](int pitch) { return (pitch - low) / 12; };

    // shift JSD over sections
    std::vector<std::map<int, double>> hists;
    for (const auto& s : c.sections) {
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        std::map<int, double> h;
        for (auto* n : notes)
            if (n->start >= a && n->start < b) h[band(n->pitch)] += double(n->duration);
        if (!h.empty()) hists.push_back(std::move(h));
    }
    if (hists.size() < 2) out.push_back(unknownValue(specs[0], "fewer than two sections contain pitched notes"));
    else {
        double s = 0;
        for (std::size_t i = 1; i < hists.size(); ++i) s += jensenShannonBits(hists[i - 1], hists[i]);
        const double m = s / double(hists.size() - 1);
        out.push_back(knownValue(specs[0], m, m, confidenceFor(hists.size() - 1, 6),
                                 "mean relative-register JS divergence " + num(m) + " over " + std::to_string(hists.size() - 1) + " section pairs (bands from the lowest pitched note)"));
    }

    // occupancy sweep
    std::map<Tick, std::vector<std::pair<int, int>>> events;
    for (auto* n : notes) {
        events[n->start].push_back({n->pitch, +1});
        events[n->start + n->duration].push_back({n->pitch, -1});
    }
    std::array<int, 128> cnt{};
    std::array<int, 11> bands{};
    int d = 0, o = 0;
    double total = 0, so = 0;
    Tick prev = events.begin()->first;
    for (const auto& [tick, ev] : events) {
        if (tick > prev && d > 0) { total += double(tick - prev); so += double(tick - prev) * o; }
        prev = tick;
        for (auto [p, delta] : ev) {
            const int before = cnt[std::size_t(p)];
            cnt[std::size_t(p)] += delta;
            const int after = cnt[std::size_t(p)];
            const auto b = std::size_t(band(p));
            if (before == 0 && after > 0) { ++d; if (bands[b]++ == 0) ++o; }
            if (before > 0 && after == 0) { --d; if (--bands[b] == 0) --o; }
        }
    }
    const double occ = so / total;
    out.push_back(knownValue(specs[1], occ, clamp01((occ - 1.0) / 4.0), confidenceFor(notes.size(), 64),
                             "time-weighted mean " + num(occ) + " octave bands, counted from the lowest pitched note, sounding together"));
    return out;
}

void applyResearchCard(MetricSpec& s) {
    if (s.family == "relative_register")
        s.card.failureModes = "drum and percussion lanes are excluded; the invariance under transposition holds only within the MIDI range and for "
                              "pitched lanes (a transposition that clips a note at 0 or 127 changes the value; core.relative_register_metamorphic)";
    else if (s.id == "melody.late_song_surprise" || s.id == "form.hierarchy_depth")
        s.card.failureModes = "doubt descriptor until a relations result settles it (research ruling MG-2051 item 5); no validity check recorded";
    else if (s.family == "versioned")
        s.card.failureModes = "catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id "
                              "(research ruling g019); no validity check recorded";
}

}  // namespace detail

}  // namespace mg::analysis
