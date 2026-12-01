# Contract: lanes.h, selection.h, render.h additions (MG-434)

```cpp
namespace mg::tl {
// lanes.h
roll::TrackStyle laneStyle(const roll::TrackPalette& p, StableId id, roll::Theme t, const roll::TrackLayerModel* layers);
struct TickSpan { Tick begin = 0, end = 0; };
TickSpan columnSpan(const roll::Viewport& vp, std::int64_t x);
struct DensityStrip { std::vector<std::uint32_t> counts; std::uint32_t max = 0; };
DensityStrip densityStrip(const roll::TrackItems* items, const roll::Viewport& vp);   // width = vp.width; null -> zeros
struct LaneCues { std::string badges, description; bool silencedBySolo = false; };
LaneCues laneCues(const TrackLane& lane, bool anySolo);
bool anySolo(const Timeline& tl);
std::optional<std::size_t> laneAt(const TimelineLayout& l, std::int64_t y, std::size_t laneCount);
roll::PixelRect clipRect(const Clip& c, const roll::Viewport& vp, int laneTop, int laneHeight);

// selection.h
class SharedSelection {
public:
    using Listener = std::function<void(const SharedSelection&)>;
    std::size_t subscribe(Listener l); void unsubscribe(std::size_t token);
    const std::vector<StableId>& tracks() const; StableId activeTrack() const; std::uint64_t serial() const;
    bool isSelected(StableId id) const;
    bool selectTrack(StableId id, bool additive = false);
    bool setActiveTrack(StableId id);
    bool clearTracks();
    bool reconcile(const Timeline& tl);
};
Status syncActiveLayer(const SharedSelection& sel, roll::TrackLayerModel& layers);

// render.h: TimelineFrame gains
//   const roll::Scene* scene; const roll::TrackPalette* palette; roll::Theme theme; const roll::TrackLayerModel* layers;
//   StableId activeTrack; std::vector<StableId> selectedTracks;
}
```

Draw-list additions: lane separators (Grid), header texts "<name> <badges>" (Label), clip blocks with
`DrawStyle{fill = lane colour, stroke = labelInk(colour), pattern = lane pattern}` (Ghost), density bars (Overlay,
one batch per lane, height = max(1, count x (laneHeight - 6) / max) for count > 0), active lane outline Thick and
selected lanes Thin (Selection), "No tracks" when empty. MG-433 markers remain the only Active-layer rectangles.

Qt view additions: `setSelectionModel(SharedSelection*)`, `setLayerModel(TrackLayerModel*)` (layer model optional;
when set, the view calls `syncActiveLayer` after lane selection and reports refusals in `statusText()`),
signal `trackActivated(quint64 trackId)`.
