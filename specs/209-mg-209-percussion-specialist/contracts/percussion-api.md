# Contract: percussion specialist (MG-209)

Header `include/midigenesis/orchestration/percussion_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kPercussionSpecialistRole = "percussion_specialist";
bool isGmPercussionKey(int key);  // 35..81
PercReview analysePercussion(const Snapshot& snapshot, const PercOptions& options = {}, const RoleContext& ctx = {});
PercResult proposeGrooves(const Snapshot& snapshot, const PercRequest& request, const RoleContext& ctx = {});
ChangeRequest percussionProposal(const Snapshot& snapshot, const PercCandidate& candidate);
Json percussionReviewToJson(const PercReview& review);
```

Guarantees:

- Results are deterministic per `ctx.seed`.
- Every returned candidate passes the playability review with zero findings in the section. That covers channel 10,
  keys 35..81, timing, duplicates, limbs and hi-hat.
- Every returned candidate respects the hits-per-bar range and the fill request, and passes its dry run (MGL and the
  MG-202 lock invariant).
- Proposals are authored by `percussion_specialist` and change nothing before user approval.
