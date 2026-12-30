// Layered piano roll bounded frame-prefix cache (MG-430). Qt-free.
#include "midigenesis/pianoroll/render_cache.h"

#include "midigenesis/core/hash.h"

namespace mg::roll {

GridCacheKey gridCacheKey(const Viewport& vp, const RenderTheme& theme, const TimeMap* timeMap) {
    GridCacheKey k;
    k.width = vp.width;
    k.height = vp.height;
    k.rowHeight = vp.rowHeight;
    k.rows = vp.rows;
    k.scrollX = vp.scrollX;
    k.scrollY = vp.scrollY;
    k.zoomNum = vp.zoom.num;
    k.zoomDen = vp.zoom.den;
    k.background = theme.background;
    k.rowAlt = theme.rowAlt;
    k.gridBar = theme.gridBar;
    k.gridBeat = theme.gridBeat;
    k.hasTimeMap = timeMap != nullptr;
    if (timeMap) {
        std::uint64_t h = kMgFnvBasis;
        auto mix = [&h](std::int64_t v) {  // eight bytes, the lowest first (MG-1026: the shared routine)
            for (int i = 0; i < 8; ++i) {
                const char byte = static_cast<char>(static_cast<unsigned char>(std::uint64_t(v) >> (8 * i)));
                h = fnv1a64Update(h, std::string_view(&byte, 1));
            }
        };
        mix(timeMap->ppq());
        mix(std::int64_t(timeMap->meters().size()));
        for (const MeterChange& m : timeMap->meters()) {
            mix(m.bar);
            mix(m.numerator);
            mix(m.denominator);
        }
        k.meterHash = h;
    }
    return k;
}

const DrawList& GridCache::get(const GridCacheKey& key, const Viewport& vp, const RenderTheme& theme,
                               const TimeMap* timeMap) {
    for (auto it = entries_.begin(); it != entries_.end(); ++it) {
        if (it->key == key) {
            ++hits_;
            if (it != entries_.begin()) entries_.splice(entries_.begin(), entries_, it);
            return entries_.front().prefix;
        }
    }
    ++misses_;
    entries_.push_front({key, buildDrawListBackground(vp, theme, timeMap)});
    while (entries_.size() > kCapacity) entries_.pop_back();
    return entries_.front().prefix;
}

void GridCache::clear() {
    entries_.clear();
    hits_ = misses_ = 0;
}

DrawList buildDrawListCached(GridCache& cache, const Scene& scene, const LayerOrder& order, const Viewport& vp,
                             const RenderTheme& theme, const TimeMap* timeMap, const std::vector<StableId>& selectedNotes) {
    const DrawList& prefix = cache.get(gridCacheKey(vp, theme, timeMap), vp, theme, timeMap);
    return buildDrawListAfter(prefix, scene, order, vp, theme, selectedNotes);
}

}  // namespace mg::roll
