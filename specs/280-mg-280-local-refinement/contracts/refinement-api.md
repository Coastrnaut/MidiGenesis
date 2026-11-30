# Contract: local refinement API (mg_core, Qt-free)

```cpp
namespace mg::evo {
bool dominates(const std::vector<double>& a, const std::vector<double>& b);
Result<RefinementResult> refine(const Composition& start, const RefinementConfig& cfg, const ScoreFn& score,
                                const ObjectivesFn& objectives = {}, const ConstraintFn& constraint = {},
                                const std::atomic<bool>* cancel = nullptr);
}
```

Guarantees: deterministic per seed without a time budget; at most `iterations` proposals; every returned state
(best, beam states, Pareto front) keeps material outside the region and locked material identical and satisfies
the constraint.
