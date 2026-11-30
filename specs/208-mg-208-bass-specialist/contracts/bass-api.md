# Contract: bass specialist (MG-208)

Header `include/midigenesis/orchestration/bass_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kBassSpecialistRole = "bass_specialist";
BassReview analyseBass(const Snapshot& snapshot, const BassOptions& options = {}, const RoleContext& ctx = {});
BassResult proposeBassLines(const Snapshot& snapshot, const BassRequest& request, const RoleContext& ctx = {});
ChangeRequest bassProposal(const Snapshot& snapshot, const BassCandidate& candidate);
Json bassReviewToJson(const BassReview& review);
```

Guarantees:

- Results are deterministic per `ctx.seed`.
- Every returned candidate passes its dry run (MGL and the MG-202 lock invariant), stays inside the register, has no
  collision, and is at least 0.1 away from the current line and from every other candidate.
- Locked tracks and sections are refused before generation.
- Proposals are authored by `bass_specialist` and change nothing before user approval.
