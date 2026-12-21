# Contract: the journey

| Step | Call | Permission | Answer used |
|---|---|---|---|
| 1 | `workspace.open_session` | read | `session_id` |
| 2 | `mgl.compile_candidate` with `session_id`, `source`, `seed` | `candidate.write` | `candidate_id`, `project_id`, `revision`, `project_changed` = false |
| 3 | `evaluate.gate` with `session_id`, `project_id`, `candidate_id` | read | `passed`, `errors`, `diagnostics`, `revision` as in step 2, `lock_reference` = project |

Refusals: step 2 without the permission gives `mcp.permission.denied` and names `candidate.write`; `chord_snap` on an engine without it, or
with a value above 1, gives `mcp.compile.invalid` and names the parameter. `candidate.list` is unchanged after each refusal.
