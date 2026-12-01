# Contract: autonomous mode (`include/midigenesis/orchestration/autonomous_mode.h`)

```cpp
namespace mg::orch {
inline constexpr const char* kAutoStartSchema = "mg.auto.start/1";
inline constexpr const char* kAutoStartEvent = "auto.start";
inline constexpr const char* kAutoStoppedSchema = "mg.auto.stopped/1";
inline constexpr const char* kAutoStoppedEvent = "auto.stopped";
inline constexpr std::int64_t kMaxAutoRequests = 10000;
inline constexpr std::int64_t kMaxAutoSeconds = 604800;
inline constexpr std::int64_t kMaxAutoCostMicros = 1000000000;

struct AutonomyLimits { std::int64_t maxRequests = 0, maxSeconds = 3600, maxCostMicros = 0; };
enum class AcceptancePolicy { StageValid, HoldAll };   // stage_valid | hold_all
enum class AutonomyStop { None, Calls, Time, Cost };     // none | calls | time | cost
struct AutonomyStart { std::uint32_t version; AutonomyLimits limits; AcceptancePolicy policy; std::string planDigest; ws::UtcTime startedAt; };
struct AutonomyUsage { std::int64_t requests, countedMicros, elapsedSeconds; AutonomyStop stopped; };
struct AutonomousStatus { std::optional<AutonomyStart> start; AutonomyUsage usage; std::vector<StagingRecord> staged;
                          std::vector<PendingPatch> held; std::vector<ModeDecision> decisions; };

Status validateLimits(const AutonomyLimits&);                       // orch.auto.limits

class AutonomousMode {
public:
    AutonomousMode(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                   ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<AutonomyStart> start(const ws::SessionId&, const AutonomyLimits&, AcceptancePolicy, const TaskActor&, std::string rationale,
                                bool restartClock = false);
    Result<AutonomyUsage> usage(const ws::SessionId&);
    Result<AutonomyUsage> admit(const ws::SessionId&, std::int64_t reserveMicros);
    Status checkTransition(const ws::TaskId&, TaskState to);
    Result<TaskTransition> transition(...);
    Result<StagingResult> stage(const ws::SessionId&, std::string_view candidateRecordHash);
    Result<ModeDecision> decidePatch(const ws::SessionId&, ws::DocumentBridge& draftPerson, std::string_view hash, DecisionChoice,
                                     const TaskActor&, std::string rationale);
    Result<ModeDecision> promote(const ws::SessionId&, ws::DocumentBridge& mainPerson, const TaskActor&, std::string rationale);
    Result<AutonomousStatus> status(const ws::SessionId&);
};
}
```

Errors: `orch.auto.mode`, `orch.auto.not_permitted`, `orch.auto.limits`, `orch.auto.not_started`, `orch.auto.limit`
(message names the reason), `orch.auto.candidate`, `orch.session.paused|closed`, passed-through `ws.*`, `cand.*`.
