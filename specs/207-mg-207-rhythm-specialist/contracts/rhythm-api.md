# Contract: rhythm specialist (MG-207)

Header `include/midigenesis/orchestration/rhythm_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kRhythmSpecialistRole = "rhythm_specialist";
MetricGrid metricGrid(int numerator, int denominator, int ppq);
double onsetDistance(const std::vector<std::pair<int, int>>& a, const std::vector<std::pair<int, int>>& b);  // Jaccard distance
RhythmReview reviewRhythm(const Snapshot& snapshot, const RhythmReviewOptions& options = {}, const RoleContext& ctx = {});
RhythmResult proposeRhythms(const Snapshot& snapshot, const RhythmRequest& request, const RoleContext& ctx = {});
ChangeRequest rhythmProposal(const Snapshot& snapshot, const RhythmCandidate& candidate);
Json rhythmReviewToJson(const RhythmReview& review);
```

Guarantees: deterministic per `ctx.seed`; every returned candidate passes its dry run (MGL and MG-202 lock
invariant) and is at least 0.2 away from the current rhythm and from every other candidate; proposals are authored
by `rhythm_specialist` and change nothing before user approval.
