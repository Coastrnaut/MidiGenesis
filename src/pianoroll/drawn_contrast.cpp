// MG-2557: contrast of drawn pixels (see drawn_contrast.h).
#include "midigenesis/pianoroll/drawn_contrast.h"

#include <algorithm>
#include <cstdint>
#include <map>

#include "midigenesis/pianoroll/palette.h"

namespace mg::roll {

namespace {
std::uint32_t key(Rgba c) { return (std::uint32_t(c.r) << 16) | (std::uint32_t(c.g) << 8) | std::uint32_t(c.b); }
Rgba fromKey(std::uint32_t k) { return {std::uint8_t(k >> 16), std::uint8_t(k >> 8), std::uint8_t(k), 255}; }
std::map<std::uint32_t, int> histogram(const PixelGrid& g, int inset) {
    std::map<std::uint32_t, int> freq;
    for (int y = inset; y < g.height - inset; ++y)
        for (int x = inset; x < g.width - inset; ++x) ++freq[key(g.at(x, y))];
    return freq;
}
}  // namespace

Rgba dominantColour(const PixelGrid& g, int inset) {
    const auto freq = histogram(g, inset);
    std::uint32_t best = 0;
    int count = -1;
    for (const auto& [k, n] : freq)
        if (n > count) count = n, best = k;  // ties: the lowest key, so the result is deterministic
    return fromKey(best);
}

DrawnLabel drawnLabelContrast(const PixelGrid& g, int inset) {
    DrawnLabel out;
    if (g.width < 2 * inset + 2 || g.height < 2 * inset + 2 || g.px.size() != std::size_t(g.width) * std::size_t(g.height)) return out;
    out.measured = true;
    out.face = out.text = dominantColour(g, inset);
    for (const auto& [k, n] : histogram(g, inset)) {
        const double r = contrastRatio(fromKey(k), out.face);
        if (r > out.ratio) out.ratio = r, out.text = fromKey(k);
    }
    return out;
}

IndicatorMeasure indicatorContrast(const PixelGrid& before, const PixelGrid& after, double target) {
    IndicatorMeasure m;
    if (before.width != after.width || before.height != after.height || before.width <= 0 || before.height <= 0 ||
        before.px.size() != after.px.size())
        return m;
    std::vector<double> ratios;
    for (std::size_t i = 0; i < before.px.size(); ++i) {
        if (key(before.px[i]) == key(after.px[i])) continue;
        ++m.changed;
        const double r = contrastRatio(after.px[i], before.px[i]);
        if (r >= target) ratios.push_back(r);
    }
    m.atTarget = int(ratios.size());
    if (!ratios.empty()) {
        std::nth_element(ratios.begin(), ratios.begin() + std::ptrdiff_t(ratios.size() / 2), ratios.end());
        m.medianRatio = ratios[ratios.size() / 2];
    }
    m.pass = m.atTarget >= std::min(before.width, before.height);
    return m;
}

TabMarkMeasure currentTabMark(const PixelGrid& tab, Rgba unselectedFace, double target) {
    TabMarkMeasure m;
    if (tab.width <= 0 || tab.height <= 0 || tab.px.size() != std::size_t(tab.width) * std::size_t(tab.height)) return m;
    m.faceRatio = contrastRatio(dominantColour(tab, 0), unselectedFace);
    for (int y = 0; y < tab.height; ++y) {
        int run = 0, best = 0;  // the longest contiguous run: glyph rows break between letters, a line does not
        for (int x = 0; x < tab.width; ++x) {
            run = contrastRatio(tab.at(x, y), unselectedFace) >= target ? run + 1 : 0;
            best = std::max(best, run);
        }
        m.rowCoverage = std::max(m.rowCoverage, double(best) / double(tab.width));
    }
    m.marked = m.faceRatio >= target || m.rowCoverage >= 0.6;
    return m;
}

}  // namespace mg::roll
