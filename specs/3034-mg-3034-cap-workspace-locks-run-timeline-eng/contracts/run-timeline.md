# Contract: run timeline (MG-3034)

```text
struct TimelineEntry { int position; std::string stage; int section; std::string track; int fromBar, toBar;
                       std::string key, mark, kind, errorCode; };
struct Cascade { TimelineEntry entry; std::size_t chain = 0, after = 0; };
struct RunTimeline { std::vector<TimelineEntry> entries; std::size_t rejected = 0, stopped = 0; std::optional<Cascade> cascade; };
RunTimeline runTimeline(const std::vector<WindowReport>& windows);
Json runTimelineJson(const RunTimeline&);   // {"schema":"mg.run_timeline/1","rejected","stopped","entries":[...],"cascade":{...}|null}
std::string runTimelineLine(const RunTimeline&);
// "timeline: R rejected, S stopped; cascade from <stage> <track> bars A-B (<kind>, <code>), N parts after it"
// "timeline: R rejected, S stopped; no cascading failure"
```

`midigenesis_ws compose`: JSON `run_timeline` and the text line only when `entries` is not empty; otherwise output unchanged.
