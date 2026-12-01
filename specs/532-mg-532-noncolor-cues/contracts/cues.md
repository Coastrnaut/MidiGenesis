# Contract: MG-532 noncolor cues (`midigenesis/timeline/cues.h`)

```cpp
namespace mg::tl {
enum class CueCategory { Lock, Proposal, Layer };
std::string_view cueCategoryName(CueCategory c);  // lock | proposal | layer
struct CueState { CueCategory category; std::string surface, state; roll::Outline outline; roll::FillPattern pattern; std::string text; };
struct CueDefect { std::string surface, a, b, reason; };
roll::Outline clipOutline(bool locked);    // None | Dashed; used by buildTimelineDrawList
roll::Outline markerOutline(bool locked);  // Thin | Dashed; used by buildTimelineDrawList
std::vector<CueState> cueCatalog(const roll::TrackPalette& p, roll::Theme t);
std::vector<CueDefect> cueDefects(const std::vector<CueState>& states);
struct CueTile { std::size_t state; roll::PixelRect rect; };
struct CueBoard { roll::DrawList list; std::vector<CueTile> tiles; };
CueBoard cueBoard(const std::vector<CueState>& states, const roll::TrackPalette& p, roll::Theme t);
}
```

Deterministic; pure. Board: one row per surface, tiles 72x28 at 8 px spacing, background = theme canvas.
