// MG-2034: section contrast and section chord-fit details. See midigenesis/analysis/section_report.h.
#include "midigenesis/analysis/section_report.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "metric_families.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

// The rules below restate metric_song.cpp (song.section_contrast, song.melody_fit_section_min) without changing it.
constexpr int kMinSectionStrong = 4;

std::pair<Tick, Tick> spanOf(const Composition& c, int startBar, int bars) {
    return {c.timeMap.barToTick(std::max(0, startBar)), c.timeMap.barToTick(std::max(0, startBar + std::max(0, bars)))};
}

struct Features {
    double onsets = 0, pitchSum = 0, pitched = 0;
    std::set<std::size_t> tracks;
};
Features featuresOf(const Composition& c, Tick a, Tick b) {
    Features f;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& t = c.tracks[i];
        for (const auto& n : t.notes) {
            if (n.start < a || n.start >= b) continue;
            f.onsets += 1;
            f.tracks.insert(i);
            if (detail::isPitched(t)) {
                f.pitchSum += n.pitch;
                f.pitched += 1;
            }
        }
    }
    return f;
}

std::string sectionLabel(const Section& s, std::size_t index) {
    if (!s.label.empty()) return s.label;
    return (s.type.empty() ? std::string("section") : s.type) + " " + std::to_string(index + 1);
}

Json optionalNumber(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

}  // namespace

SectionContrastReport sectionContrastReport(const Composition& c) {
    SectionContrastReport r;
    const auto segs = songContrastSegments(c);
    r.source = segs.empty() ? "none" : segs.front().declared ? "declared" : "fallback_8_bar_blocks";
    struct Measured {
        std::string label;
        int bars;
        Features f;
    };
    std::vector<Measured> m;
    for (const auto& s : segs) {
        const auto [a, b] = spanOf(c, s.startBar, s.bars);
        Features f = featuresOf(c, a, b);
        ContrastSegment seg;
        seg.label = s.label;
        seg.firstBar = s.startBar;
        seg.bars = s.bars;
        seg.onsets = static_cast<int>(f.onsets);
        seg.skipped = !(f.onsets > 0 && s.bars > 0);
        r.segments.push_back(seg);
        if (!seg.skipped) m.push_back({s.label, s.bars, std::move(f)});
    }
    if (m.size() < 2) {
        r.reason = "fewer than two segments with onsets (no declared sections and fewer than 16 bars, or silent)";
        return r;
    }
    double sum = 0;
    for (std::size_t i = 0; i + 1 < m.size(); ++i) {
        const auto& X = m[i].f;
        const auto& Y = m[i + 1].f;
        ContrastPair p;
        p.from = m[i].label;
        p.to = m[i + 1].label;
        const double dx = X.onsets / m[i].bars, dy = Y.onsets / m[i + 1].bars;
        p.density = std::fabs(dx - dy) / std::max(dx, dy);
        double d = p.density;
        int parts = 1;
        if (X.pitched > 0 && Y.pitched > 0) {
            p.registerShift = std::min(1.0, std::fabs(X.pitchSum / X.pitched - Y.pitchSum / Y.pitched) / 12.0);
            d += *p.registerShift;
            ++parts;
        }
        const double ax = double(X.tracks.size()), ay = double(Y.tracks.size());
        p.parts = std::fabs(ax - ay) / std::max(ax, ay);
        d += p.parts;
        ++parts;
        p.contrast = d / parts;
        sum += p.contrast;
        r.pairs.push_back(std::move(p));
    }
    r.value = sum / double(r.pairs.size());
    return r;
}

Json sectionContrastReportJson(const SectionContrastReport& r) {
    JsonArray segs, pairs;
    for (const auto& s : r.segments)
        segs.push_back(Json(JsonObject{{"bars", Json(s.bars)}, {"first_bar", Json(s.firstBar)}, {"label", Json(s.label)},
                                       {"onsets", Json(s.onsets)}, {"skipped", Json(s.skipped)}}));
    for (const auto& p : r.pairs)
        pairs.push_back(Json(JsonObject{{"contrast", Json(p.contrast)}, {"density", Json(p.density)}, {"from", Json(p.from)},
                                        {"parts", Json(p.parts)}, {"register", optionalNumber(p.registerShift)}, {"to", Json(p.to)}}));
    return Json(JsonObject{{"metric", Json("song.section_contrast")}, {"pairs", Json(std::move(pairs))},
                           {"reason", r.reason.empty() ? Json() : Json(r.reason)}, {"schema", Json(kSectionContrastReportSchema)},
                           {"segments", Json(std::move(segs))}, {"source", Json(r.source)}, {"value", optionalNumber(r.value)}});
}

SectionFitReport sectionFitReport(const Composition& c) {
    SectionFitReport r;
    if (c.chords.empty()) {
        r.reason = "no chord map";
        return r;
    }
    // Melody tracks, chord at an onset, chord tones and strong beats as in song.melody_fit_section_min.
    const MelodySource src = melodySource(c);
    std::vector<const Track*> mel;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t) && t.channel != kPercussionChannel && !t.notes.empty() &&
            std::find(src.tracks.begin(), src.tracks.end(), t.name) != src.tracks.end())
            mel.push_back(&t);
    std::vector<const ChordEvent*> chords;
    for (const auto& ch : c.chords) chords.push_back(&ch);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    const std::vector<int> tensions = harmonicSettingsFrom(c).tensions;
    const int ppq = c.timeMap.ppq();
    auto chordAt = [&](Tick t) {
        const ChordEvent* cur = nullptr;
        for (const ChordEvent* ch : chords) {
            if (ch->start > t) break;
            if (t < ch->start + ch->duration) cur = ch;
        }
        return cur;
    };
    auto chordTone = [&](const ChordEvent* ch, int pitch) {
        if (!ch) return false;
        const int p = theory::pc(pitch);
        if (std::any_of(ch->pitchClasses.begin(), ch->pitchClasses.end(), [&](int x) { return theory::pc(x) == p; })) return true;
        return std::any_of(tensions.begin(), tensions.end(), [&](int t) { return theory::pc(ch->root + t) == p; });
    };
    auto strongBeat = [&](Tick start) {
        const auto pos = c.timeMap.tickToBar(std::max<Tick>(0, start));
        return pos.tickInBar == 0 || (c.timeMap.meterAtBar(pos.bar).numerator == 4 && pos.tickInBar == 2 * Tick(ppq));
    };
    std::vector<std::size_t> order(c.sections.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return c.sections[a].startBar < c.sections[b].startBar; });
    double low = 2;
    for (std::size_t i : order) {
        const auto& s = c.sections[i];
        const auto [a, b] = spanOf(c, s.startBar, s.bars);
        SectionFit f;
        f.label = sectionLabel(s, i);
        f.firstBar = s.startBar;
        for (const Track* t : mel)
            for (const auto& n : t->notes) {
                if (n.start < a || n.start >= b || !strongBeat(n.start)) continue;
                ++f.strong;
                if (chordTone(chordAt(n.start), n.pitch)) ++f.on;
            }
        f.excluded = f.strong < kMinSectionStrong;
        if (!f.excluded) {
            f.share = double(f.on) / double(f.strong);
            low = std::min(low, *f.share);
        }
        r.sections.push_back(std::move(f));
    }
    if (low > 1.5) {
        r.reason = "no section with at least four strong-beat melody notes";
        return r;
    }
    r.minimum = low;
    for (const auto& f : r.sections)
        if (f.share && *f.share == low) r.tied.push_back(f.label);
    return r;
}

Json sectionFitReportJson(const SectionFitReport& r) {
    JsonArray secs, tied;
    for (const auto& f : r.sections)
        secs.push_back(Json(JsonObject{{"excluded", Json(f.excluded)}, {"first_bar", Json(f.firstBar)}, {"label", Json(f.label)},
                                       {"on", Json(f.on)}, {"reason", f.excluded ? Json("fewer than four strong-beat melody notes") : Json()},
                                       {"share", optionalNumber(f.share)}, {"strong", Json(f.strong)}}));
    for (const auto& t : r.tied) tied.push_back(Json(t));
    return Json(JsonObject{{"metric", Json("song.melody_fit_section_min")}, {"minimum", optionalNumber(r.minimum)},
                           {"reason", r.reason.empty() ? Json() : Json(r.reason)}, {"schema", Json(kSectionFitReportSchema)},
                           {"sections", Json(std::move(secs))}, {"tied", Json(std::move(tied))}});
}

}  // namespace mg::analysis
