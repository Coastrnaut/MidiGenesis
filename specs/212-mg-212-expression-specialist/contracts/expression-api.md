# Contract: expression specialist (MG-212)

Header `include/midigenesis/orchestration/expression_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
inline constexpr const char* kExpressionSpecialistRole = "expression_specialist";
std::string exprShapeName(ExprShape s);
std::optional<ExprShape> exprShapeFromName(const std::string& name);
int expressionWeight(const Composition& c, Tick t);  // 3 bar line, 2 half bar, 1 beat, 0 off beat
ExprReview analyseExpression(const Snapshot& snapshot, const ExprOptions& options = {}, const RoleContext& ctx = {});
ExprResult proposeExpression(const Snapshot& snapshot, const ExprRequest& request, const RoleContext& ctx = {});
ChangeRequest expressionProposal(const Snapshot& snapshot, const ExprCandidate& candidate);
Json expressionReviewToJson(const ExprReview& review);
```

Guarantees:

- The result depends only on the snapshot and request; `ctx.seed` is ignored. Offline unless a provider is passed
  (commentary only).
- Every returned candidate keeps pitch, count and order of the shaped notes, bounds velocity offsets by depth/2
  around the pre-shaping mean and timing shifts by maxShift, keeps velocities in 1..127, changes nothing outside the
  shaped runs, never increases the jitter of the property it changes (velocity for velocity shapes, timing for the
  ritardando), leaves no velocity-jitter finding after a velocity shape,
  and passes its dry run (MGL compile and the MG-202 lock invariant).
- Proposals are plan revisions authored by `expression_specialist` and change nothing before user approval.
