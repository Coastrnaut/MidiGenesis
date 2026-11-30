# Contract: counterpoint specialist (MG-210)

Header `include/midigenesis/orchestration/counterpoint_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kCounterpointSpecialistRole = "counterpoint_specialist";
std::optional<CpStyle> counterpointStyle(const std::string& name);  // "species" | "free"
std::string validateStyle(const CpStyle& s);                         // "" when valid
CpReview analyseCounterpoint(const Snapshot& snapshot, const CpOptions& options = {}, const RoleContext& ctx = {});
CpResult proposeCounterpoint(const Snapshot& snapshot, const CpRequest& request, const RoleContext& ctx = {});
ChangeRequest counterpointProposal(const Snapshot& snapshot, const CpCandidate& candidate);
Json counterpointReviewToJson(const CpReview& review);
```

Guarantees:

- Deterministic per `ctx.seed`; offline unless a provider is passed (commentary only).
- Every returned candidate has a two-voice section with zero violations of its style (no crossing unless allowed,
  no parallel perfects when forbidden, dissonance treatment and share, spacing, similar run) and passes its dry run
  (MGL and the MG-202 lock invariant).
- Proposals are authored by `counterpoint_specialist` and change nothing before user approval.
