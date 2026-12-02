# Contract: orch::SongSessionPlanner (MG-593)

Header `midigenesis/orchestration/llm_song_plan.h`, mg_core (no Qt, no network).

```cpp
struct PlanProviderLabel { std::string provider, providerKind, model; bool mock = false; };
struct PlanReason { std::string code, where, message; };
struct FallbackAnnouncement { std::string reason; bool shown = false; };
enum class LlmPlanStatus { Proposed, NeedsRepair, Refused, ProviderFailed, OfflineFallback };

ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model, int maxTokens,
                                     const std::vector<PlanReason>& repairReasons = {});
std::optional<std::string> extractMgl(std::string_view reply);
struct LlmPlanCheck { bool ok; PlanDraft draft; std::string mgl; std::vector<PlanReason> reasons; };
LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base);

class SongSessionPlanner {
  Result<PlanAsk>       begin(const PlanDraft& base, std::string briefHash, const PlanProviderLabel& who);
  Result<PlanStep>      receive(PlanAsk& ask, const ai::StructuredResponse& reply);  // Proposed/Refused/ProviderFailed
                                                                                     // or NeedsRepair with ask updated
  Result<LlmPlanOutcome> run(ai::ModelProvider& p, const PlanDraft& base, std::string briefHash, std::string model = "");
  Result<LlmPlanOutcome> planOffline(const PlanDraft& base, std::string briefHash, const FallbackAnnouncement& a);
  Result<PlanAdoption>  adoptAndStart(std::string_view attempt, const PlanDraft& reviewed, DurableSessionConfig cfg,
                                      SessionService& sessions, const TaskActor& actor);
  Result<std::vector<PlanAttemptView>> history();
  Result<std::optional<PlanProvenance>> provenanceOf(std::string_view plan);
};
```

Error codes: `orch.llmplan.not_permitted` (adopt by agent/system), `orch.llmplan.unknown` (no such attempt), `orch.llmplan.not_proposed` (refused/failed attempt), `orch.llmplan.adopted` (second adoption), `orch.llmplan.fallback_not_shown`, `orch.llmplan.state` (receive on a finished ask), `ws.service.read_only`, `ws.store.*`, MG-452/359/367 errors.

Reason codes: `plan.llm.empty`, `plan.llm.no_mgl`, `plan.llm.too_large`, `mgl.*` (checker), `plan.*` (plan editor fields), `plan.llm.no_sections`.

Invariants: a request event commits before `begin`/`receive` returns the request to send; a result event commits before an outcome is returned; at most 2 sends per attempt; the planner never calls a provider in `begin`, `receive`, `planOffline`, `adoptAndStart`, `history`.
