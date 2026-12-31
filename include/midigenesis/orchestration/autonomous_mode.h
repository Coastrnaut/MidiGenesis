#pragma once
// Autonomous mode (MG-369). Contract: specs/369-mg-369-autonomous-mode/contracts/autonomous-mode.md.
// autocreator.md section 6: "Autonomous: explicit instruction/limits to generate full-song draft branch; no changes to
// accepted main until user promotes, locks and exclusions always enforced." An autonomous MG-359 session (always on a
// draft) does nothing before the person's explicit start, which records the limits (requests, elapsed seconds, cost in
// micro-units), the acceptance policy and the plan digest (and counts as the MG-367 plan approval). Before every provider
// request the dispatcher asks admit(): the request count (MG-340 journal attempts of the session), the elapsed time
// since the first start (persisted) and the journal's counted cost (unknown costs keep their conservative reservation)
// are checked; a refusal is recorded once per start version and reason and stops further task starts. Safe results are
// staged on the draft with a checkpoint each (MG-368 rules); main changes only by the person's promotion. Nothing here
// sends, queues or retries provider work. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::orch {

inline constexpr const char* kAutoStartSchema = "mg.auto.start/1";
inline constexpr const char* kAutoStartEvent = "auto.start";
inline constexpr const char* kAutoStoppedSchema = "mg.auto.stopped/1";
inline constexpr const char* kAutoStoppedEvent = "auto.stopped";
inline constexpr std::int64_t kMaxAutoRequests = 10000;
inline constexpr std::int64_t kMaxAutoSeconds = 604800;
inline constexpr std::int64_t kMaxAutoCostMicros = 1000000000;

struct AutonomyLimits {
    std::int64_t maxRequests = 0;    // 0..10,000 (0 = no provider request)
    std::int64_t maxSeconds = 3600;  // 1..604,800
    std::int64_t maxCostMicros = 0;  // 0..1,000,000,000 (0 = no paid request)
    bool operator==(const AutonomyLimits&) const = default;
};
Status validateLimits(const AutonomyLimits& limits);  // orch.auto.limits

enum class AcceptancePolicy { StageValid, HoldAll };
std::string_view acceptancePolicyName(AcceptancePolicy p);  // stage_valid | hold_all
std::optional<AcceptancePolicy> acceptancePolicyFromName(std::string_view n);

enum class AutonomyStop { None, Calls, Time, Cost };
std::string_view autonomyStopName(AutonomyStop r);  // none | calls | time | cost

struct AutonomyStart {
    std::uint32_t version = 0;
    AutonomyLimits limits;
    AcceptancePolicy policy = AcceptancePolicy::StageValid;
    std::string planDigest;
    ws::UtcTime startedAt;
    bool operator==(const AutonomyStart&) const = default;
};

struct AutonomyUsage {
    std::int64_t requests = 0;
    std::int64_t countedMicros = 0;
    std::int64_t elapsedSeconds = 0;
    AutonomyStop stopped = AutonomyStop::None;  // a stop recorded on the current start version
};

struct AutonomousStatus {
    std::optional<AutonomyStart> start;
    AutonomyUsage usage;
    std::vector<StagingRecord> staged;
    std::vector<PendingPatch> held;
    std::vector<ModeDecision> decisions;
};

class AutonomousMode {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services and the journal must share one store and outlive the controller.
    AutonomousMode(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                   ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // The person's explicit start (or restart with new limits). Errors: orch.auto.not_permitted, orch.auto.mode,
    // orch.auto.limits, orch.auto.rationale, orch.session.closed, ws.store.*.
    Result<AutonomyStart> start(const ws::SessionId& session, const AutonomyLimits& limits, AcceptancePolicy policy, const TaskActor& actor,
                                std::string rationale, bool restartClock = false);
    Result<AutonomyUsage> usage(const ws::SessionId& session, Status* whole = nullptr);  // MG-5313: `whole`: was everything read to its end?
    // Before each provider request (before the MG-340 intent). Errors: orch.auto.not_started, orch.session.paused|closed,
    // orch.auto.limit (message names calls, time or cost; recorded once per start version and reason).
    // MG-758: `pendingRequests` counts requests the caller already sent outside the journal in this run (the loop's
    // mock fixture requests); they count against the request limit like journal attempts.
    Result<AutonomyUsage> admit(const ws::SessionId& session, std::int64_t reserveMicros, std::int64_t pendingRequests = 0);
    // Autonomous sessions: starts need a start record and no stop on the current version. Other modes pass.
    Status checkTransition(const ws::TaskId& task, TaskState to);
    Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor& actor, std::string reason);
    // Policy stage_valid: MG-368 staging, then a stage checkpoint of the draft; hold_all: hold.
    Result<StagingResult> stage(const ws::SessionId& session, std::string_view candidateRecordHash);
    Result<ModeDecision> decidePatch(const ws::SessionId& session, ws::DocumentBridge& draftPerson, std::string_view candidateRecordHash,
                                     DecisionChoice choice, const TaskActor& actor, std::string rationale);
    Result<ModeDecision> promote(const ws::SessionId& session, ws::DocumentBridge& mainPerson, const TaskActor& actor, std::string rationale,
                                 PromotionSummary* summary = nullptr,  // MG-834: merge, see promoteDraft
                                 const AcceptedFindings& accepted = {}, const PromotionShown* shown = nullptr);
    Result<AutonomousStatus> status(const ws::SessionId& session);

private:
    ws::UtcTime now() const;
    Result<SessionView> autonomous(const ws::SessionId& session);
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::RequestJournal* journal_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
