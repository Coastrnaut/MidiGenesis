# Contract: task DAG (MG-358)

The task DAG is declared in the header `midigenesis/orchestration/task_dag.h`. It is part of mg_core and does not use Qt.

## Errors

| Code | Raised when |
|---|---|
| `orch.dag.key` | A plan key has an invalid format. |
| `orch.dag.duplicate` | A plan key is already used. |
| `orch.dag.unknown` | A key or prerequisite is unknown. |
| `orch.dag.self` | A task depends on itself. |
| `orch.dag.limit` | More than 512 tasks, more than 64 prerequisites or more than 64 sections. |
| `orch.dag.region` | A region is invalid, a section has zero bars, or plan sections overlap. |
| `orch.dag.role` | The role is not a built-in profile. |
| `orch.dag.cycle` | A dependency would create a cycle. The message contains a path such as `a -> b -> c -> a`. |
| `orch.dag.json` | The JSON has a malformed shape. |

Every refusal leaves the graph unchanged. Adding an edge that already exists succeeds and stores nothing new, so a repeated add is idempotent.

## Ready computation

`readyTasks(graph, states)` treats a key that is missing from `states` as queued.

- **ready**: queued tasks whose prerequisites are all `succeeded`, in topological order.
- **blocked**: queued tasks that are not ready. Each one lists the prerequisites that have not succeeded, in prerequisite order.

## JSON

```json
{"schema":"mg.task.dag/1","tasks":[{"key","kind","role","region":{"song":true}|{"label","from","to"},"prerequisites":[...]}]}
```

- Tasks appear in insertion order.
- Prerequisites appear in insertion order.

## Default song plan

`planSongDag(sections)` builds the plan for an ordered list of sections. Overlapping sections and invalid sections are refused. The plan has 4 + 4N tasks for N sections. Its edges follow the precedence table and connect only tasks whose regions overlap.
