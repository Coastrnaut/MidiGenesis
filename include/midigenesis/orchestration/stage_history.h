#pragma once
// Stage history (MG-476). Contract: specs/476-mg-476-stage-history/contracts/stage-history.md.
// The recorded timeline of one durable song session (MG-359): the seven session stages with their status (completed,
// current, skipped, not reached) and the recorded times and actors of the stage changes that started and completed
// them, and every session event in stored order - creation, stage, mode and status changes, the person's decisions
// (MG-367..369), pause/resume/cancel records and any other session record by its kind - merged with the checkpoints
// taken on the session's branch since its creation (MG-342/343). It is a projection of append-only events only: no
// time is estimated or interpolated, no stage is completed from task states, unknown records are listed rather than
// dropped, and the same records give byte-identical text after the workspace is reopened. Times are recorded UTC
// values. Building the history stores nothing and contacts no provider. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class StageStatus { Completed, Current, Skipped, NotReached };
std::string_view stageStatusName(StageStatus s);  // completed | current | skipped | not reached
enum class TimelineKind { Created, Stage, Mode, Status, Decision, Checkpoint, Other };
std::string_view timelineKindName(TimelineKind k);  // created | stage | mode | status | decision | checkpoint | other

struct StageMark {
    ws::UtcTime at;
    std::string actor;
};

struct StageRow {
    DurableSessionStage stage = DurableSessionStage::Plan;
    StageStatus status = StageStatus::NotReached;
    std::optional<StageMark> started;
    std::optional<StageMark> completed;  // for skipped: the recorded jump over it
};

struct TimelineEntry {
    ws::UtcTime at;
    TimelineKind kind = TimelineKind::Other;
    std::string eventKind;  // stored event kind
    std::string actor;      // stored actor ("" when the record has none)
    std::string detail;     // from the stored payload
    std::string event;      // event id
    std::string text() const;  // "<UTC> <kind> by <actor>: <detail>"
};

struct StageHistory {
    ws::SessionId session;
    std::string branch;
    ws::UtcTime created;
    std::vector<StageRow> stages;  // plan .. done
    std::vector<TimelineEntry> entries;
    std::vector<std::string> notes;  // malformed records, scan limits
    std::string text() const;
};

// Errors: orch.session.*, ws.*. Stores nothing; deterministic.
Result<StageHistory> buildStageHistory(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session);

}  // namespace mg::orch
