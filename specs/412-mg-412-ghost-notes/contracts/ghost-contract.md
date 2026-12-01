# Contract: ghost notes (MG-412)

`include/midigenesis/pianoroll/hittest.h`:

```cpp
enum class HitPolicy : std::uint8_t { ActiveTrackOnly, AllEditable, Inspect };
struct HitCandidate { StableId noteId; StableId trackId; HitPart part; bool editable; bool context = false; };
```

- ActiveTrackOnly (focus): candidates only from the active layer (if visible); `context` always false.
- AllEditable: unchanged (active if editable, then other editable layers front to back); `context` true for non-active.
- Inspect: every visible layer, active first then front to back; for context candidates `editable == false` always.
- Invariant (tested): no policy other than AllEditable ever returns an editable candidate whose track is not active.

`include/midigenesis/pianoroll/drawlist.h`:

```cpp
enum class DrawLayer : std::uint8_t { Background, Grid, Ghost, GhostEdge, Active, Selection, Overlay, Label };
inline constexpr std::uint8_t kGhostAlphaFloor = 48;
struct RenderTheme { ... std::uint8_t ghostAlpha = 96; bool dimGhosts = true; ... };
std::uint8_t effectiveGhostAlpha(const RenderTheme&);
```

Draw order: ... Grid, Ghost fills (layer order, per-track runs, outline None), GhostEdge outlines (same order), Active,
Selection, Label. `noteRectCount()` and `drawnNotes()` count Ghost and Active fill rects only.
