// Arrangement timeline section markers (MG-433). See include/midigenesis/timeline/markers.h.
#include "midigenesis/timeline/markers.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <limits>
#include <numeric>

namespace mg::tl {

namespace {

constexpr std::int64_t kI64Max = std::numeric_limits<std::int64_t>::max();

bool mulOk(std::int64_t a, std::int64_t b, std::int64_t* out) {  // a, b >= 0
    if (a != 0 && b > kI64Max / a) return false;
    *out = a * b;
    return true;
}

std::string lower(std::string_view s) {
    std::string r(s);
    for (char& c : r) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return r;
}

std::string kindTitle(SectionKind k) {
    std::string s(sectionKindName(k));
    if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}

}  // namespace

std::string_view sectionKindName(SectionKind k) {
    switch (k) {
        case SectionKind::Intro: return "intro";
        case SectionKind::Build: return "build";
        case SectionKind::Theme: return "theme";
        case SectionKind::Break: return "break";
        case SectionKind::Climax: return "climax";
        case SectionKind::Outro: return "outro";
        case SectionKind::Custom: return "custom";
    }
    return "custom";
}

SectionKind sectionKindOf(std::string_view type) {
    struct Entry { const char* word; SectionKind kind; };
    static constexpr std::array<Entry, 24> kTable{{
        {"intro", SectionKind::Intro}, {"introduction", SectionKind::Intro},
        {"build", SectionKind::Build}, {"buildup", SectionKind::Build}, {"build-up", SectionKind::Build},
        {"riser", SectionKind::Build}, {"prechorus", SectionKind::Build}, {"pre-chorus", SectionKind::Build},
        {"theme", SectionKind::Theme}, {"verse", SectionKind::Theme}, {"chorus", SectionKind::Theme},
        {"hook", SectionKind::Theme}, {"a", SectionKind::Theme}, {"b", SectionKind::Theme},
        {"break", SectionKind::Break}, {"breakdown", SectionKind::Break}, {"bridge", SectionKind::Break},
        {"interlude", SectionKind::Break},
        {"climax", SectionKind::Climax}, {"drop", SectionKind::Climax}, {"peak", SectionKind::Climax},
        {"outro", SectionKind::Outro}, {"ending", SectionKind::Outro}, {"coda", SectionKind::Outro},
    }};
    const std::string w = lower(type);
    for (const auto& e : kTable)
        if (w == e.word) return e.kind;
    return SectionKind::Custom;
}

Result<std::int64_t> exactMicros(const TimeMap& tm, Tick t) {
    if (t < 0) return Result<std::int64_t>::fail("timeline.tick_range", "negative tick");
    // numerator = sum over tempo segments of ticks x microsPerQuarter; one floor division by ppq at the end.
    std::int64_t num = 0;
    Tick pos = 0;
    std::int64_t mpq = 500000;
    const auto& tempos = tm.tempos();
    std::size_t i = 0;
    for (; i < tempos.size() && tempos[i].tick <= 0; ++i) mpq = tempos[i].microsPerQuarter;
    auto add = [&](Tick until) -> bool {
        std::int64_t prod = 0;
        if (!mulOk(until - pos, mpq, &prod) || prod > kI64Max - num) return false;
        num += prod;
        pos = until;
        return true;
    };
    for (; i < tempos.size() && tempos[i].tick < t; ++i) {
        if (!add(tempos[i].tick)) return Result<std::int64_t>::fail("timeline.time_overflow", "time computation exceeds 63 bits");
        mpq = tempos[i].microsPerQuarter;
    }
    if (!add(t)) return Result<std::int64_t>::fail("timeline.time_overflow", "time computation exceeds 63 bits");
    return num / tm.ppq();
}

std::string formatMicros(std::int64_t us) {
    if (us < 0) us = 0;
    const std::int64_t ms = us / 1000;
    char buf[48];
    std::snprintf(buf, sizeof buf, "%lld:%02lld.%03lld", static_cast<long long>(ms / 60000),
                  static_cast<long long>((ms / 1000) % 60), static_cast<long long>(ms % 1000));
    return buf;
}

Result<std::vector<SectionMarker>> buildMarkers(const Timeline& tl) {
    const TimeMap& tm = tl.timeMap();
    std::vector<SectionMarker> out;
    out.reserve(tl.sections().size());
    for (const auto& e : tl.sections()) {
        SectionMarker m;
        m.section = e.index;
        m.key = e.key;
        m.kind = sectionKindOf(e.type);
        m.label = e.label;
        m.type = e.type;
        m.firstBar = e.startBar;
        m.bars = e.bars;
        m.begin = e.begin;
        m.end = e.end;
        m.locked = e.locked;
        auto b = exactMicros(tm, e.begin);
        if (!b.ok()) return b.error();
        auto en = exactMicros(tm, e.end);
        if (!en.ok()) return en.error();
        m.beginMicros = b.value();
        m.endMicros = en.value();
        const MeterChange mc = tm.meterAtBar(e.startBar);
        m.meterNum = mc.numerator;
        m.meterDen = mc.denominator;
        m.microsPerQuarter = 500000;
        for (const auto& tc : tm.tempos()) {
            if (tc.tick <= e.begin) m.microsPerQuarter = tc.microsPerQuarter;
            else if (tc.tick < e.end) m.tempoChangesInside.push_back(tc);
        }
        for (const auto& mtr : tm.meters()) {
            if (mtr.bar <= e.startBar || mtr.bar >= e.startBar + e.bars) continue;
            m.meterChangesInside.push_back(mtr);
        }
        m.description = kindTitle(m.kind) + " '" + m.label + "' (" + m.type + "), bars " + std::to_string(m.firstBar + 1) + "-" +
                        std::to_string(m.firstBar + m.bars) + " (" + std::to_string(m.bars) + (m.bars == 1 ? " bar" : " bars") +
                        "), starts " + formatMicros(m.beginMicros) + ", lasts " + formatMicros(m.endMicros - m.beginMicros) +
                        (m.locked ? ", locked" : "");
        out.push_back(std::move(m));
    }
    return out;
}

roll::PixelRect markerRect(const SectionMarker& m, const roll::Viewport& vp, int y, int h) {
    const std::int64_t x0 = vp.xOfTick(m.begin);
    const std::int64_t x1 = std::max(x0 + 1, vp.xOfTick(m.end));
    return {x0, y, x1 - x0, h};
}

std::vector<std::size_t> markerDrawOrder(const std::vector<SectionMarker>& ms) {
    std::vector<std::size_t> order(ms.size());
    std::iota(order.begin(), order.end(), std::size_t(0));
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return ms[a].begin < ms[b].begin; });
    return order;
}

MarkerHit hitFor(const SectionMarker& m) { return {m.section, m.key, m.begin, m.end}; }

std::optional<MarkerHit> markerAt(const std::vector<SectionMarker>& ms, const roll::Viewport& vp, std::int64_t x) {
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < ms.size(); ++i) {
        const roll::PixelRect r = markerRect(ms[i], vp, 0, 1);
        if (x < r.x || x >= r.x + r.w) continue;
        if (!best || ms[i].begin >= ms[*best].begin) best = i;  // later-starting (then higher index) is on top
    }
    if (!best) return std::nullopt;
    return hitFor(ms[*best]);
}

std::optional<std::size_t> adjacentMarker(const std::vector<SectionMarker>& ms, std::optional<std::size_t> current, int direction) {
    const auto order = markerDrawOrder(ms);
    if (order.empty() || direction == 0) return std::nullopt;
    if (!current) return direction > 0 ? order.front() : order.back();
    const auto it = std::find(order.begin(), order.end(), *current);
    if (it == order.end()) return direction > 0 ? order.front() : order.back();
    if (direction > 0) return it + 1 == order.end() ? std::nullopt : std::optional<std::size_t>(*(it + 1));
    return it == order.begin() ? std::nullopt : std::optional<std::size_t>(*(it - 1));
}

}  // namespace mg::tl
