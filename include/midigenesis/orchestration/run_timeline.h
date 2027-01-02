#pragma once
// MG-3034: the run timeline of a compose: every part (window) that was not accepted, in run order, marked rejected (an
// answer arrived and was not accepted) or stopped (no usable answer), and the earliest cascading failure (the first part
// after which no part was accepted, when that chain holds at least two parts). Built from the run's report only: it
// sends nothing and changes nothing. Accepted = windowAccepted (merged only). An engine window that wrote nothing and
// asked nobody (analysis, no attempt, empty patch: nothing was planned there) is left out, as the workflow leaves it out
// of its missing parts. Positions stay run positions among all windows.
// Contract: specs/3034-mg-3034-cap-workspace-locks-run-timeline-eng/contracts/run-timeline.md.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/full_song_workflow.h"

namespace mg::orch {

// Not "TimelineEntry": stage_history.h has a TimelineEntry in this namespace, and two types of one name break both.
struct RunTimelineEntry {
    int position = 0;   // 1-based run position among all windows
    std::string stage;  // foundation | rhythm | orchestration
    int section = 0;
    std::string track;
    int fromBar = 1, toBar = 1;
    std::string key;
    std::string mark;  // rejected | stopped
    std::string kind;  // windowClass
    std::string errorCode;
};

struct Cascade {
    RunTimelineEntry entry;
    std::size_t chain = 0, after = 0;  // chain >= 2; after = chain - 1
};

struct RunTimeline {
    std::vector<RunTimelineEntry> entries;
    std::size_t rejected = 0, stopped = 0;
    std::optional<Cascade> cascade;
};

// In the workflow's own order (windowRunOrder), so the harmony of a stage comes before its lead.
RunTimeline runTimeline(const std::vector<WindowReport>& windows);
// {"schema":"mg.run_timeline/1","rejected","stopped","entries":[...],"cascade":{...}|null}
Json runTimelineJson(const RunTimeline& t);
// "timeline: R rejected, S stopped; cascade from <stage> <track> bars A-B (<kind>, <code>), N parts (1 part) after it" or
// "timeline: R rejected, S stopped; no cascading failure".
std::string runTimelineLine(const RunTimeline& t);

}  // namespace mg::orch
