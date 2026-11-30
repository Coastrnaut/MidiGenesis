# Contract: orchestrator role (MG-211)

Header `include/midigenesis/orchestration/orchestrator.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kOrchestratorRole = "orchestrator";
OrcLayer orchestraLayer(const Track& track);
std::string orchestraLayerName(OrcLayer layer);
OrcAssignment resolveInstrument(const mgl::Document& plan, const Track& track);
OrcReview analyseOrchestration(const Snapshot& snapshot, const OrcOptions& options = {}, const RoleContext& ctx = {});
OrcResult proposeOrchestration(const Snapshot& snapshot, const OrcRequest& request, const RoleContext& ctx = {});
ChangeRequest orchestrationProposal(const Snapshot& snapshot, const OrcCandidate& candidate);
Json orchestrationReviewToJson(const OrcReview& review);
```

Guarantees:

- Deterministic per `ctx.seed`; offline unless a provider is passed (commentary only).
- Every returned candidate's section part has zero range, polyphony and articulation findings for its instrument,
  no masking or crowding warning involving the track, no foreground doubling unless requested, and passes its dry
  run (MGL and the MG-202 lock invariant).
- Proposals are authored by `orchestrator` and change nothing before user approval.
