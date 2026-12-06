# Contract: stop rules and anytime records (MG-761, R6-092)

Header `include/midigenesis/orchestration/autonomy_stop.h` (mg_core, Qt-free).

```cpp
struct StopRules { int patience = 2; double margin = 0.01; int maxIterations = 8;
                   std::optional<int> evaluationBudget; bool sessionBudget = true;
                   const std::atomic<bool>* cancel = nullptr; };
std::optional<std::string> validateStopRules(const StopRules&);
struct LoopObjective { int satisfied = 0; int guardViolations = 0; double chebyshev = 0; Json toJson() const; };
LoopObjective loopObjective(const LoopEvaluation&);
bool improves(const LoopObjective& candidate, const LoopObjective& best, double margin);
class RuleStopPolicy : public StopPolicy {           // name "rules"
public: RuleStopPolicy(StopRules, AutonomousMode&, ws::SessionId);
        std::optional<std::string> stop(const LoopProgress&) override; };
Result<StateCheck> checkLoopState(ws::WorkspaceService&, std::string_view branch, const LoopRun&);
```

Rule names, in check order: `satisfied`, `budget_requests`, `budget_seconds`, `budget_cost`, `budget_evaluations`,
`patience`, `max_iterations`, `cancelled`.

Run JSON additions (`mg.auto.loop/1`): `anytime: [{iteration, evaluations, provider_calls, input_tokens, output_tokens,
cost_micros, cost_label, elapsed_seconds, best_satisfied, hard_total, families: {brief: [s, n], chord_fit: [s, n],
located: [s, n]}, best_revision, objective: {satisfied, guard_violations, chebyshev}}]`, `state_check: {status,
selected, stored, recorded_satisfied, rechecked_satisfied}`.
