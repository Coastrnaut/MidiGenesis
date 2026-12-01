# Contract: large-score indexing (mg::roll, Qt-free)

```cpp
// scene.h (additions; existing signatures unchanged)
const NoteItem* Scene::findNote(StableId noteId) const;   // O(1) expected
const TrackItems* Scene::track(StableId trackId) const;   // O(1) expected
// IntervalIndex::query also skips blocks whose [minPitch, maxPitch] misses the pitch range.

// render_cache.h
struct GridCacheKey { ... bool operator==(const GridCacheKey&) const = default; };
GridCacheKey gridCacheKey(const Viewport& vp, const RenderTheme& theme, const TimeMap* tm);
class GridCache {
public:
    static constexpr std::size_t kCapacity = 16;
    std::size_t size() const; std::size_t hits() const; std::size_t misses() const; void clear();
};
DrawList buildDrawListCached(GridCache& cache, const Scene&, const LayerOrder&, const Viewport&, const RenderTheme&,
                             const TimeMap* tm = nullptr, const std::vector<StableId>& selected = {});  // == buildDrawList

// stress.h
Composition stressSong(std::uint64_t seed, std::size_t notes = 100000, int tracks = 7, int bars = 160);
```
