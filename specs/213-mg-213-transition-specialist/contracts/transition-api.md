# Contract: transition specialist (MG-213)

Header `include/midigenesis/orchestration/transition_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kTransitionSpecialistRole = "transition_specialist";
std::string trDeviceName(TrDevice d);
std::optional<TrDevice> trDeviceFromName(const std::string& name);
std::string trDeviceStrategy(TrDevice d);  // tr_motif_pickup, tr_drum_fill, ...
TrReview analyseTransitions(const Snapshot& snapshot, const TrOptions& options = {}, const RoleContext& ctx = {});
TrResult proposeTransitions(const Snapshot& snapshot, const TrRequest& request, const RoleContext& ctx = {});
ChangeRequest transitionProposal(const Snapshot& snapshot, const TrCandidate& candidate);
Json transitionReviewToJson(const TrReview& review);
```

Guarantees:

- Deterministic per `ctx.seed`; offline unless a provider is passed (commentary only).
- Every returned candidate regenerates only the window bar and restores the planned engine. All of its window notes
  start in the window, end by the boundary, and lie in the track's register or playable keys. No other note changes.
  Where a detector exists, the requested device is confirmed. The candidate passes its dry run (MGL and the MG-202
  lock invariant).
- Proposals are authored by `transition_specialist` and change nothing before user approval.
