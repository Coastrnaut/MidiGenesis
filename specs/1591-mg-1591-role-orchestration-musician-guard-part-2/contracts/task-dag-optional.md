# Contract: optional tasks (MG-1591)

- `addTask`: optional without fallback, fallback over 200 bytes, or fallback on a required task -> `orch.dag.fallback`.
- `readyTasks(graph, states)`: a prerequisite is satisfied when Succeeded, or when optional and Cancelled (one
  FallbackUse per such edge). Blocked entries carry `reason`.
- `checkCanStart(graph, states, key)`: unknown key -> `orch.dag.unknown`; any unsatisfied prerequisite ->
  `orch.dag.blocked` with message "<key> cannot start: <reason>"; otherwise ok.
