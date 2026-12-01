# Contract: range.h and additions (MG-435)

```cpp
namespace mg::tl {
struct RangeScope {
    Tick begin = 0, end = 0; int firstBar = 0, endBar = 0; bool barAligned = false;
    std::vector<StableId> tracks, notes; std::size_t heldOver = 0, locked = 0;
    std::vector<std::string> sections; std::string fingerprint;
    bool operator==(const RangeScope&) const = default;
};
struct BarRange { int first = 0, end = 0; };       // half-open
BarRange extendBars(int anchorBar, int focusBar);   // [min, max + 1)
int barAtColumn(const Timeline& tl, const roll::Viewport& vp, std::int64_t x);  // bar of firstTickAtX(max(x, ...))
// tracks empty -> all lanes. `song` must be the snapshot `tl` was built from (timeline.timeline_stale otherwise).
Result<RangeScope> selectTicks(const Timeline& tl, const Composition& song, Tick begin, Tick end, std::vector<StableId> tracks = {});
Result<RangeScope> selectBars(const Timeline& tl, const Composition& song, int firstBar, int endBar, std::vector<StableId> tracks = {});
Result<RangeScope> selectSectionRange(const Timeline& tl, const Composition& song, std::size_t section, std::vector<StableId> tracks = {});
Status validateScope(const RangeScope& s, const Composition& song);                       // timeline.selection_stale
Result<RangeScope> remapScope(const RangeScope& s, const Timeline& tl, const Composition& song);
std::string scopeText(const RangeScope& s, const Timeline& tl);
Json scopeJson(const RangeScope& s);
roll::PixelRect rangeBand(const RangeScope& s, const roll::Viewport& vp);  // x = x(begin), w = max(1, x(end) - x(begin)); y/h unset (0)

// selection.h
class SharedSelection { ... const std::optional<RangeScope>& range() const; bool setRange(RangeScope r); bool clearRange(); };
// render.h: TimelineFrame gains `const RangeScope* range` and `std::string rangeText`.
}
// view: signal rangeSelected(qint64 begin, qint64 end); marker click -> section scope (all tracks) set into the shared
// selection; lane canvas click -> bar scope for the lane's track (anchor); shift+click -> extendBars(anchor, bar);
// Shift+Left/Right -> extend the focus bar by one; Escape -> clearRange.
```
