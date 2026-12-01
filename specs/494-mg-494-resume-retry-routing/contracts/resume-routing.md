# Contract: MG-494 Resume/retry routing

## ai::ToolLoopJournal (include/midigenesis/ai/toolloop.h)

```cpp
class ToolLoopJournal {
public:
    virtual ~ToolLoopJournal() = default;
    virtual std::optional<StructuredResponse> savedResponse(int iteration) = 0;          // replay: no send
    virtual std::optional<ProviderFailure> beforeSend(int iteration, const StructuredRequest& req) = 0;  // refusal: nothing sent
    virtual std::optional<ProviderFailure> afterResponse(int iteration, const StructuredResponse& r) = 0; // failure stops the loop
    virtual std::optional<ToolOutcome> savedToolResult(int iteration, const ToolCall& call) = 0;   // replay or lost substitute
    virtual std::optional<ProviderFailure> beforeTool(int iteration, const ToolCall& call) = 0;
    virtual std::optional<ProviderFailure> afterTool(int iteration, const ToolCall& call, const ToolOutcome& o) = 0;
};
// ToolLoopOptions::journal (nullptr = MG-174 behaviour unchanged). ToolLoopResult gains providerCalls,
// replayedTurns, replayedToolResults.
```

## ws::DurableToolLoop (include/midigenesis/workspace/durable_tool_loop.h)

```cpp
struct DurableLoopOptions {
    ai::ToolLoopOptions loop;                                   // loop.journal is set by the runner
    std::function<bool(std::string_view providerToolName)> rerunSafe;  // empty = nothing is re-run
    std::function<std::optional<ProviderAttemptId>()> ledgerAttempt;   // e.g. the chain's persistent budget layer
    std::optional<int> recordLimit;  // test seam: simulate an interruption after N records (ws.toolloop.interrupted)
};
struct DurableLoopRun {
    ai::ToolLoopResult result;
    LoopStatus status;
    int providerCalls = 0, replayedTurns = 0, replayedToolResults = 0, lostToolResults = 0;
    bool resentAfterUnknown = false;  // model nondeterminism: the re-sent answer may differ from the lost one
};
Result<DurableLoopRun> runDurableToolLoop(WorkspaceStore&, IdGenerator&, const TaskId&, std::string loopId,
    ai::ModelProvider&, const ai::StructuredRequest&, const std::vector<ai::ClientTool>&, DurableLoopOptions = {});
Result<LoopInfo> loopStatus(WorkspaceStore&, const TaskId&, std::string_view loopId);      // read-only
Result<std::vector<LoopInfo>> openLoops(WorkspaceStore&);                                    // read-only
Status resolveUnknownTurn(WorkspaceStore&, IdGenerator&, const TaskId&, std::string_view loopId, Resolution choice,
                          const Actor&, bool acknowledgePossibleDuplicateCharge, bool billable = true);
```

Errors: `ws.toolloop.id`, `ws.toolloop.changed`, `ws.toolloop.integrity`, `ws.toolloop.not_found`,
`ws.toolloop.not_permitted`, `ws.toolloop.confirmation`, `ws.toolloop.state`, `ws.service.read_only`, `ws.store.*`.
Loop failure codes (in `result.failure`): `toolloop.decision_needed`, `toolloop.abandoned`, `toolloop.interrupted`,
`toolloop.record` plus MG-174 codes.

## Linked reservation (provider_budget.h)

```cpp
ReservationRequest PersistentBudgetProvider::reservationFor(const ai::StructuredRequest&) const;
Status PersistentBudgetProvider::adoptReservation(const ProviderAttemptId&);  // single use; next send only
struct LinkedIntent { ProviderAttemptRecord reservation; Intent intent; };
Result<LinkedIntent> recordLinkedIntent(RequestJournal&, ProviderBudgetPort&, const ReservationRequest&, IntentInput);
Result<ProviderBudgetRecord> ProviderBudgetLedger::renewSession(std::string_view from, std::string to,
                                                               BudgetLimitValues limits, const Actor&);
```
Adoption refusals (nothing sent): `budget.adopt_state` (not reserved), `budget.adopt_binding` (other role/profile).
`recordLinkedIntent` errors: ledger errors, journal errors (the reservation is then settled failed_unsent, zero
charge). `renewSession` errors: `ws.budget.not_permitted`, `ws.budget.no_session`, `ws.budget.exists`,
`ws.budget.label`, `ws.budget.limits`.

## Retry policy (retry_policy.h)

`RetryRunOptions::ledger`: `{ProviderBudgetPort* port; ReservationRequest reservation; std::function<Status(const
ProviderAttemptId&)> adopt;}`. When set, each attempt's intent is a linked intent and `adopt` is called before its
dispatch; `first.reserveMicros` must be 0.

## Factory (provider_factory.h)

`enum class RetryOwner { Pipeline, DurablePolicy }`; `ProviderChainOptions::retryOwner`; `ChainRecord::retryOwner`
(`pipeline` / `durable_policy`); `ProviderChain::adoptReservation(id)` (`factory.no_persistent_budget` without the
layer) and `reservationFor(req)`. Build error `factory.retry_owner`.

## orch::resume routing (resume_routing.h)

```cpp
Result<ResumeOverview> resumeOverview(ws::WorkspaceStore&);   // read-only
class ResumeRouter {
    Result<AssignmentRecord> switchProvider(const ws::TaskId&, std::string targetProfile, bool consentConfirmed, const ws::Actor&);
};
```
Errors: `orch.resume.not_permitted`, `orch.resume.same_profile`, `orch.resume.consent`, `orch.resume.unresolved`,
plus MG-360 assignment errors.
