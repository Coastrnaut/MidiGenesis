#pragma once
// Layered piano roll: bounded cache of the static part of a frame (MG-430). Qt-free, part of mg_core.
// The background rows and bar/beat grid of a frame depend only on the view geometry, the theme's canvas/grid colours
// and the meter map, not on the notes. GridCache keeps the last kCapacity such prefixes (least recently used
// eviction) so repeated frames at the same view (repaints while hovering, playhead updates, overlays) reuse them.
// buildDrawListCached() returns exactly what buildDrawList() returns; only the work differs.
#include <cstddef>
#include <cstdint>
#include <list>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"

namespace mg::roll {

struct GridCacheKey {
    std::int32_t width = 0, height = 0, rowHeight = 0;
    std::int64_t scrollX = 0, scrollY = 0, zoomNum = 0, zoomDen = 0;
    Rgba background{}, rowAlt{}, gridBar{}, gridBeat{};
    bool hasTimeMap = false;
    std::uint64_t meterHash = 0;  // ticks per quarter and every meter change
    std::vector<int> rows{};      // MG-1503
    bool operator==(const GridCacheKey&) const = default;
};

GridCacheKey gridCacheKey(const Viewport& vp, const RenderTheme& theme, const TimeMap* timeMap);

class GridCache {
public:
    static constexpr std::size_t kCapacity = 16;
    // The cached prefix for `key`, building it with buildDrawListBackground() on a miss.
    const DrawList& get(const GridCacheKey& key, const Viewport& vp, const RenderTheme& theme, const TimeMap* timeMap);
    std::size_t size() const { return entries_.size(); }
    std::size_t hits() const { return hits_; }
    std::size_t misses() const { return misses_; }
    void clear();

private:
    struct Entry {
        GridCacheKey key;
        DrawList prefix;
    };
    std::list<Entry> entries_;  // most recently used first
    std::size_t hits_ = 0, misses_ = 0;
};

DrawList buildDrawListCached(GridCache& cache, const Scene& scene, const LayerOrder& order, const Viewport& vp,
                             const RenderTheme& theme, const TimeMap* timeMap = nullptr,
                             const std::vector<StableId>& selectedNotes = {});

}  // namespace mg::roll
