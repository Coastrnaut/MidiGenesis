# Contract: harmony specialist (MG-206)

Header `include/midigenesis/orchestration/harmony_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kHarmonySpecialistRole = "harmony_specialist";
std::string voicingProblem(const std::vector<int>& pitches, int root, const std::vector<int>& pcs, int low = 0, int high = 127);
HarmonyReview reviewHarmonyPlan(const Snapshot& snapshot, const HarmonyReviewOptions& options = {}, const RoleContext& ctx = {});
HarmonyPlanResult planProgressions(const Snapshot& snapshot, const HarmonyRequest& request, const RoleContext& ctx = {});
ChangeRequest harmonyProposal(const Snapshot& snapshot, const HarmonyCandidate& candidate);
ModulationResult modulationProposal(const Snapshot& snapshot, const ModulationRequest& request);
Json harmonyReviewToJson(const HarmonyReview& review);
```

Guarantees: deterministic per `ctx.seed`; candidates never change kept bars (spec FR-004) and pass the MG-202 lock
invariant in their dry run; proposals are authored by `harmony_specialist` and change nothing before user approval;
error results carry no candidates.
