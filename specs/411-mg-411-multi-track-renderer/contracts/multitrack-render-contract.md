# Contract: multi-track rendering and note identity (MG-411)

Header: `include/midigenesis/pianoroll/drawlist.h` (mg_core, Qt-free).

```cpp
struct DrawnNote {
    std::uint32_t paintIndex = 0;
    DrawLayer layer = DrawLayer::Ghost;  // Ghost (context) or Active
    StableId trackId = 0;
    StableId noteId = 0;
    std::int32_t x = 0, y = 0, w = 0, h = 0;
    bool operator==(const DrawnNote&) const = default;
};
// Every note rectangle of the Ghost and Active layers in paint order; trackId from scene.findNote (0 if unknown).
std::vector<DrawnNote> drawnNotes(const DrawList& list, const Scene& scene);
// Front-most drawn note covering pixel (x, y) (half-open rects); nullopt when none.
std::optional<DrawnNote> topDrawnNoteAt(const std::vector<DrawnNote>& notes, std::int64_t x, std::int64_t y);
// Canonical fixture text (see data-model.md).
std::string drawnNotesText(const DrawList& list, const Scene& scene, StableId active);
```

Builder rule change (documented in the MG-407 contract): within the Ghost and Active layers, batches are merged only
inside one track's run; each track starts a new run. Uniqueness of (layer, kind, style) holds per run. The command
log format is unchanged.

Qt view (`src/gui/pianoroll_raster.h`):

```cpp
void LayeredRollWidget::setLayerModel(const mg::roll::TrackLayerModel& model);   // order_ = model.renderOrder()
void LayeredRollWidget::setTrackPalette(const mg::roll::TrackPalette& p, mg::roll::Theme t,
                                        const mg::roll::TrackLayerModel* layers = nullptr);  // theme_ = makeRenderTheme(...)
```

Neither call changes the song or persists anything.
