# Contract: music theorist role (MG-204)

Header `include/midigenesis/orchestration/theorist.h`, namespace `mg::orch`, mg_core.

```cpp
TheoryReview reviewHarmony(const Snapshot& snapshot, const TheoryOptions& options = {}, const RoleContext& ctx = {});
std::optional<ChangeRequest> theoristProposal(const TheoryReview& review, const Snapshot& snapshot);
Json theoryReviewToJson(const TheoryReview& r);
std::string findingSeverityName(FindingSeverity s);
```

Guarantees:

1. The snapshot is never modified. The output is deterministic, and the findings do not depend on the provider.
2. Every finding is linked to a score chord, and its bar is that chord's start bar.
3. The proposal is authored by `music_theorist` and contains only revise_chord operations on harmony bars with no locked occurrence. It is nullopt when nothing is suggested.
4. The provider commentary is at most 600 bytes of validated text. Failures leave it empty and record the fallback reason in the provenance.
