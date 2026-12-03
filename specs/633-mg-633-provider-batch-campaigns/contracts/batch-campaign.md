# Contract: batch campaign (MG-633)

Header `include/midigenesis/orchestration/batch_campaign.h`, namespace `mg::orch`. Part of mg_core: no Qt, no network.

```cpp
enum class CampaignLane { Claude, Qwen, Offline };            // claude | qwen | offline (also the role budget name)
struct CampaignStage { std::string key, title; CampaignLane lane; int maxOutputTokens = 2048; int repairTurns = 0; };
std::vector<CampaignStage> defaultSongStages();
struct CampaignBrief { std::string id, text; };
struct CampaignSpec { std::string label; std::vector<CampaignBrief> briefs; std::vector<CampaignStage> stages;
                      ws::BudgetLimitValues limits; std::optional<ws::BudgetLimitValues> claudeLimits, qwenLimits; };

struct CampaignLaneBinding {               // the caller's provider chain for one lane
    ai::ModelProvider* provider = nullptr; // outermost layer (validation, audit, privacy, budget, consent ...)
    std::function<Result<ws::ReservationRequest>(const ai::StructuredRequest&)> reservationFor;
    std::function<Status(const ws::ProviderAttemptId&)> adoptReservation;
};
CampaignLaneBinding laneFromBudgetLayer(ai::ModelProvider& top, ws::PersistentBudgetProvider& layer);
struct CampaignLanes { std::optional<CampaignLaneBinding> claude, qwen; };

struct CampaignStepContext { std::string campaign; CampaignBrief brief; CampaignStage stage; int turn;
                             std::map<std::string, std::string> outputs; std::vector<std::string> repairReasons; };
struct StageCheck { bool ok = false; std::string output; std::vector<std::string> reasons; };
struct CampaignStageHandler {
    std::function<ai::StructuredRequest(const CampaignStepContext&)> request;
    std::function<StageCheck(const CampaignStepContext&, std::string_view reply)> check;
    std::function<Result<std::string>(const CampaignStepContext&)> offline;
};
enum class CampaignPoint { BeforeSend, AfterSend, AfterResult };
using CampaignStopHook = std::function<bool(CampaignPoint, std::string_view stepKey)>;

class BatchCampaign {
public:
    BatchCampaign(ws::WorkspaceService& song, ws::ProviderBudgetPort& port, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<std::string> create(const CampaignSpec& spec);
    Result<CampaignRunReport> run(std::string_view campaign, CampaignLanes& lanes, const CampaignStageHandler& handler,
                                  const CampaignStopHook& stop = {});
    Result<CampaignView> view(std::string_view campaign);                 // read-only
    Result<std::vector<CampaignPendingDecision>> pending(std::string_view campaign);   // read-only
    Status resolve(std::string_view campaign, std::string_view request, CampaignChoice choice, const ws::Actor& actor,
                   bool acknowledgePossibleDuplicateCharge = false);
};
```

## Errors

`orch.campaign.spec` (invalid spec), `orch.campaign.exists` (budget label taken), `orch.campaign.unknown`,
`orch.campaign.lane_missing` (a stage's lane has no binding; checked before anything is recorded),
`orch.campaign.binding` (reservation names another budget or role; nothing sent), `orch.campaign.handler`,
`orch.campaign.not_permitted` (resolution not by a person), `orch.campaign.not_pending`, `orch.campaign.confirmation`
(retry of a dispatched billable request without acknowledgement), `orch.campaign.persistence`, `ws.service.read_only`,
`ws.budget.*`, `ws.store.*`.

## Run report

`stop`: `completed` (every brief terminal or held), `budget` (a reservation was refused: nothing sent),
`interrupted` (stop hook), `persistence`. Counters: sent, released, finishedFromStored, offlineSteps, held, uncertain.

## Guarantees

1. Provider stage order per request: reserve -> request event -> [BeforeSend] -> adopt -> send (layer: dispatch mark,
   inner send, settle) -> [AfterSend] -> result event -> [AfterResult] -> decision event.
2. No step with a request and no result is sent again unless its reservation was never dispatched or the person chose
   retry.
3. The view reads only; its totals are `ProviderBudgetLedger::usage` of the campaign budget.
4. Events never contain raw replies, credentials, URLs or paths; outputs are stored only after the handler's check.
