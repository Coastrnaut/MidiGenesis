# Contract: markers.h, render.h, timeline_view.h (MG-433)

```cpp
namespace mg::tl {
enum class SectionKind : std::uint8_t { Intro, Build, Theme, Break, Climax, Outro, Custom };
std::string_view sectionKindName(SectionKind);            // "intro" ... "custom"
SectionKind sectionKindOf(std::string_view type);         // data-model kind table
Result<std::int64_t> exactMicros(const TimeMap& tm, Tick t);  // timeline.tick_range, timeline.time_overflow
std::string formatMicros(std::int64_t us);                // "m:ss.mmm"

struct SectionMarker { std::size_t section; std::string key; SectionKind kind; std::string label, type;
    int firstBar, bars; Tick begin, end; std::int64_t beginMicros, endMicros; int meterNum, meterDen;
    std::uint32_t microsPerQuarter; std::vector<TempoChange> tempoChangesInside; std::vector<MeterChange> meterChangesInside;
    bool locked; std::string description; };
struct MarkerHit { std::size_t section; std::string key; Tick begin, end; };

Result<std::vector<SectionMarker>> buildMarkers(const Timeline& tl);   // index order = section order
roll::PixelRect markerRect(const SectionMarker& m, const roll::Viewport& vp, int y, int h);
std::vector<std::size_t> markerDrawOrder(const std::vector<SectionMarker>& ms);
std::optional<MarkerHit> markerAt(const std::vector<SectionMarker>& ms, const roll::Viewport& vp, std::int64_t x);
std::optional<std::size_t> adjacentMarker(const std::vector<SectionMarker>& ms, std::optional<std::size_t> current, int direction);
}
// render.h
namespace mg::tl {
struct TimelineLayout { int width = 800, height = 200, headerWidth = 120, minimapHeight = 0, markerRowHeight = 22, laneHeight = 28;
    roll::Viewport canvasViewport(const roll::Viewport& vp) const; };   // vp with width = width - headerWidth
struct TimelineTheme { roll::Rgba background, header, text, grid, focus, markerFill, markerLocked; };
TimelineTheme timelineTheme(const roll::TrackPalette& p, roll::Theme t);
struct TimelineFrame { const Timeline* timeline; const std::vector<SectionMarker>* markers; std::optional<std::size_t> focusedMarker; };
roll::DrawList buildTimelineDrawList(const TimelineFrame& f, const TimelineLayout& l, const roll::Viewport& vp, const TimelineTheme& th);
}
// src/gui/timeline_view.h
namespace mg::gui {
class ArrangementTimelineView : public QWidget {   // accessibleName "Arrangement timeline"
signals: void sectionActivated(int section, qint64 begin, qint64 end);
public: explicit ArrangementTimelineView(StudioDocument* doc, QWidget* parent = nullptr);
    const mg::tl::Timeline* timeline() const; const std::vector<mg::tl::SectionMarker>& markers() const;
    mg::roll::DrawList currentDrawList() const; void setViewport(const mg::roll::Viewport&); QString statusText() const;
};
}
```

Draw-list contract: background, marker rects in draw order (style per locked/unlocked; focused marker outline
Thick, locked Dashed), label texts clipped to markers at least 24 px wide, all in canvas coordinates offset by
`headerWidth`. The view's `currentDrawList()` equals `buildTimelineDrawList` for the same inputs.
