#pragma once
// Provider batch campaigns (MG-633, Round 5, research EP-12). Contract:
// specs/633-mg-633-provider-batch-campaigns/contracts/batch-campaign.md.
// A campaign takes N briefs through a stage table (default: the research song stages S0-S8 with the pilot P0
// corrections, docs/lab/production-strategy.md sections 3 and 7): Claude-lane stages are the leverage points, Qwen-lane
// stages carry the volume, offline stages contact no provider. The campaign owns sequencing, money and durability; the
// stage contents (request, guard check, offline step) come from a caller-supplied handler.
// - Money lives only in the MG-485 provider budget ledger: create() opens the session budget `campaign:<label>` with
//   one role budget per provider lane (`claude`, `qwen`). Every provider request is reserved there first (the amount the
//   lane's persistent budget layer would reserve, MG-494 reservationFor), then a write-ahead `campaign.step.request`
//   event names the reservation, then the lane's chain adopts it (MG-494 adoptReservation): the chain's budget layer
//   commits the dispatch mark, sends once and settles. A reservation for another budget or role is refused (nothing
//   sent); a refused reservation stops the run (stop "budget", nothing sent).
// - State lives only in the song workspace event log (MG-593/MG-631 write-ahead pattern, subject = workspace id, schema
//   mg.campaign/1): created, step.request, step.released, step.result (checked output as a blob, never the raw reply),
//   step.decision and step.resolved. run() is also resume: it folds the events with the ledger rows. Decided steps are
//   skipped; a stored result without a decision is decided without any provider call; a reservation that was never
//   marked dispatched was provably never sent, so it is released (failed_unsent, no charge) and the step is sent once;
//   every other request without a stored result (dispatched, uncertain, or settled by the chain) may have reached the
//   provider: the step is uncertain, its brief is held, the other briefs continue, and it is NEVER resent
//   automatically. Only the person resolves it (retry, which needs an acknowledged possible duplicate charge when the
//   request was dispatched on a billable lane, or abandon). Provider failures are stored and hold their brief (never
//   retried or sent elsewhere automatically). A guard refusal gets at most the stage's repair turns.
// - view() is read-only: every reservation of the campaign budget with its state and amounts, per-lane and session
//   totals from ProviderBudgetLedger::usage, pending decisions and the mock flag.
// The campaign never changes the song's revisions, branches or locks. One thread per BatchCampaign; each event is one
// store transaction. The budget port must not be a writer-queue port called from a writer-queue job. Part of mg_core:
// no Qt, no network (provider instances come from the caller's provider chain).
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kCampaignEventSchema = "mg.campaign/1";
inline constexpr const char* kCampaignCreatedEvent = "campaign.created";
inline constexpr const char* kCampaignRequestEvent = "campaign.step.request";
inline constexpr const char* kCampaignReleasedEvent = "campaign.step.released";
inline constexpr const char* kCampaignResultEvent = "campaign.step.result";
inline constexpr const char* kCampaignDecisionEvent = "campaign.step.decision";
inline constexpr const char* kCampaignResolvedEvent = "campaign.step.resolved";
inline constexpr const char* kCampaignReleasedCode = "campaign.released";
inline constexpr const char* kCampaignBudgetPrefix = "campaign:";
inline constexpr std::size_t kMaxCampaignBriefs = 64;
inline constexpr std::size_t kMaxCampaignBriefBytes = 16384;
inline constexpr std::size_t kMaxCampaignStages = 32;
inline constexpr std::size_t kMaxCampaignOutputBytes = 65536;
inline constexpr std::size_t kMaxCampaignReasons = 10;
inline constexpr std::size_t kMaxCampaignReasonBytes = 200;
inline constexpr int kMaxCampaignRepairTurns = 1;
inline constexpr int kMaxCampaignOutputTokens = 32768;
inline constexpr const char* kCampaignMockStatement =
    "Mock providers: the numbers describe the scripts and the harness, not the behaviour or cost of any real model.";

enum class CampaignLane { Claude, Qwen, Offline };
std::string_view campaignLaneName(CampaignLane l);  // claude | qwen | offline (also the role budget name)
std::optional<CampaignLane> campaignLaneFromName(std::string_view name);

struct CampaignStage {
    std::string key;    // [A-Za-z0-9._-]{1,16}, unique
    std::string title;  // <= 64 bytes
    CampaignLane lane = CampaignLane::Offline;
    int maxOutputTokens = 2048;  // 1..32768 (provider lanes)
    int repairTurns = 0;         // 0..1
};
// S0 spec (claude), S1 plan with hook (claude), S1.5 lint (offline), S2 alternative hooks (qwen), S3 compile (offline),
// S4 measure (offline), S5a first critique (qwen), S5b final critique (claude), S6 revise (offline), S7 select (qwen),
// S8 export (offline).
std::vector<CampaignStage> defaultSongStages();

struct CampaignBrief {
    std::string id;    // [a-z0-9_-]{1,32}, unique
    std::string text;  // 1..16384 bytes
};

struct CampaignSpec {
    std::string label;  // [a-z0-9-]{1,40}; the budget is `campaign:<label>`
    std::vector<CampaignBrief> briefs;  // 1..64
    std::vector<CampaignStage> stages = defaultSongStages();  // 1..32
    ws::BudgetLimitValues limits;  // session budget of the campaign
    std::optional<ws::BudgetLimitValues> claudeLimits, qwenLimits;  // role budgets (absent: unlimited within the session)
};
// Errors: orch.campaign.spec.
Status validateCampaignSpec(const CampaignSpec& spec);

// The caller's provider chain for one lane (the studio's ProviderChain offers all three).
struct CampaignLaneBinding {
    ai::ModelProvider* provider = nullptr;  // outermost layer of the chain
    std::function<Result<ws::ReservationRequest>(const ai::StructuredRequest&)> reservationFor;
    std::function<Status(const ws::ProviderAttemptId&)> adoptReservation;
    // MG-1134: ok when every answer's cost is recorded (PersistentBudgetProvider::settlePending). While it fails the
    // campaign sends nothing and stops with `persistence`. May be empty.
    std::function<Status()> settlePending;
};
// Binding for a chain whose persistent budget layer is `layer` (core chains and tests); both must outlive the campaign run.
CampaignLaneBinding laneFromBudgetLayer(ai::ModelProvider& top, ws::PersistentBudgetProvider& layer);
struct CampaignLanes {
    std::optional<CampaignLaneBinding> claude, qwen;
};

struct CampaignStepContext {
    std::string campaign;
    CampaignBrief brief;
    CampaignStage stage;
    int turn = 1;  // 2 = repair
    std::map<std::string, std::string> outputs;  // accepted outputs of the brief's earlier stages, by stage key
    std::vector<std::string> repairReasons;     // the refused reply's reasons (repair turns)
};
struct StageCheck {
    bool ok = false;
    std::string output;                // stored when ok (<= 64 KiB)
    std::vector<std::string> reasons;  // stored bounded when refused
};
struct CampaignStageHandler {
    std::function<ai::StructuredRequest(const CampaignStepContext&)> request;                   // provider lanes
    std::function<StageCheck(const CampaignStepContext&, std::string_view reply)> check;        // provider lanes
    std::function<Result<std::string>(const CampaignStepContext&)> offline;                     // offline lane
};

// Test seam: return true to stop the run exactly at that point (as a crash would). Step keys are brief/stage/turn.
enum class CampaignPoint { BeforeSend, AfterSend, AfterResult };
std::string_view campaignPointName(CampaignPoint p);  // before_send | after_send | after_result
using CampaignStopHook = std::function<bool(CampaignPoint, std::string_view stepKey)>;

struct CampaignRunReport {
    std::string stop;  // completed | budget | interrupted | persistence | text_too_long (MG-4314)
    std::string stopDetail;
    std::size_t sent = 0, released = 0, finishedFromStored = 0, offlineSteps = 0, repairs = 0;
    std::size_t briefsDone = 0, briefsHeld = 0, briefsFailed = 0, briefsAbandoned = 0, uncertain = 0;
    Json toJson() const;
};

enum class CampaignChoice { Retry, Abandon };
std::string_view campaignChoiceName(CampaignChoice c);  // retry | abandon

struct CampaignPendingDecision {
    std::string request;  // the request event id
    std::string brief, stage, step;
    int turn = 1;
    std::string reason;  // uncertain | provider_failed
    std::string providerAttempt;
    bool dispatched = false;
    bool billable = true;
    bool acknowledgementRequired = true;
    std::vector<CampaignChoice> choices;  // retry, abandon
    std::string explanation;              // plain sentence
};

struct CampaignReservation {
    std::string providerAttempt, request, brief, stage, lane, model, state;  // state: attemptStateName or "released"
    int turn = 0;
    bool dispatched = false;
    std::int64_t reservedInputTokens = 0, reservedOutputTokens = 0;
    std::optional<std::int64_t> reservedCostMicros;
    ws::AttemptCharge charged;
};
struct CampaignStepView {
    std::string stage, state;  // pending | decided | stored | uncertain | held | failed | abandoned | released
    int turns = 0;
    std::string decision;
};
struct CampaignBriefView {
    std::string id, state;  // pending | running | done | held | failed | abandoned
    std::vector<CampaignStepView> steps;
};
struct CampaignView {
    std::string campaign, label, budget;
    bool mock = false;
    std::vector<CampaignBriefView> briefs;
    std::vector<CampaignReservation> reservations;
    ws::BudgetUsage session, claude, qwen;
    ws::BudgetLimitValues limits;
    std::vector<CampaignPendingDecision> pending;
    Json toJson() const;
};

class BatchCampaign {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The service (and its store) and the port must outlive the campaign. One thread.
    BatchCampaign(ws::WorkspaceService& song, ws::ProviderBudgetPort& port, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Validates, opens the budget, stores the briefs and the campaign.created event. Returns the campaign id.
    // Errors: orch.campaign.spec, orch.campaign.exists, ws.service.read_only, ws.budget.*, ws.store.*.
    Result<std::string> create(const CampaignSpec& spec);
    // Runs or resumes. Errors: orch.campaign.unknown, orch.campaign.lane_missing, orch.campaign.handler,
    // orch.campaign.binding, ws.service.read_only, ws.store.*. Budget refusal, interruption and persistence failure are
    // stops in the report (nothing sent for the refused request).
    Result<CampaignRunReport> run(std::string_view campaign, CampaignLanes& lanes, const CampaignStageHandler& handler,
                                  const CampaignStopHook& stop = {});
    Result<CampaignView> view(std::string_view campaign);                               // read-only
    Result<std::vector<CampaignPendingDecision>> pending(std::string_view campaign);    // read-only
    // The person's decision about an uncertain or failed request. Errors: orch.campaign.not_permitted (not a user),
    // orch.campaign.unknown, orch.campaign.not_pending, orch.campaign.confirmation, ws.service.read_only, ws.store.*.
    Status resolve(std::string_view campaign, std::string_view request, CampaignChoice choice, const ws::Actor& actor,
                   bool acknowledgePossibleDuplicateCharge = false);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    ws::ProviderBudgetPort* port_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
