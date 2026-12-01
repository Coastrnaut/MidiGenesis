# Contract: timeline comparison (MG-445)

`include/midigenesis/arrange/timeline_compare.h` (namespace `mg::arrange`, mg_core):

```cpp
enum class TrackPresence { Both, BeforeOnly, AfterOnly };
struct CompareTrack { StableId id; std::string name; TrackPresence presence; bool propertiesChanged; int added, removed, changed, unchanged; };
struct CompareCell { std::size_t track; int startBar, endBar; std::string label; int added, removed, changed; };
struct SectionChange { std::string label, what; };
struct TimelineComparison { std::string beforeLabel, afterLabel, beforeFingerprint, afterFingerprint;
                            std::vector<CompareTrack> tracks; std::vector<CompareCell> cells; std::vector<SectionChange> sections;
                            int chordsAdded, chordsRemoved; bool keyChanged, tempoChanged, meterChanged; int beforeBars, afterBars;
                            bool identical() const; std::string text() const; };
TimelineComparison compareTimelines(const Composition& before, const Composition& after, std::string beforeLabel = "before",
                                    std::string afterLabel = "after");
struct VersionRef { std::string ref, label, token; Composition score; };
Result<VersionRef> readVersion(ws::WorkspaceService&, std::string_view ref);                  // read only
Result<TimelineComparison> compareVersions(ws::WorkspaceService&, std::string_view before, std::string_view after);
```

Qt: `ArrangementTimelineView::viewportChanged()` signal (person scroll/zoom); `TimelineComparisonPanel(StudioDocument*)`
object names `timelineComparePanel`, `timelineCompareBefore`, `timelineCompareAfter`, `timelineCompareMode`,
`timelineCompareRun`, `timelineCompareBeforeLabel`, `timelineCompareAfterLabel`, `timelineCompareStrip`,
`timelineCompareDiff`, `timelineCompareStatus` (plus the two embedded timeline views).
