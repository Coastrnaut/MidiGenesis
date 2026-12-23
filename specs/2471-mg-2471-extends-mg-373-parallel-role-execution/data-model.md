# Data model: MG-2471

## mg.edit.transaction_scope/1
| field | type | rule |
|---|---|---|
| schema | string | `mg.edit.transaction_scope/1` |
| surfaces | array | exactly `gui`, `cli`, `mcp`, `agent_batch`, in that order |
| surfaces[].name | string | surface name |
| surfaces[].actor | string | `user` (gui), `user_cli` (cli), `agent:<role>` (mcp, agent_batch) |
| surfaces[].unit | array of string | `change_request`, `change_sequence` (agent_batch: `candidate_save`) |
| surfaces[].serialization | string | `single_writer_head_recheck` |
| surfaces[].writes | string | `any_branch` (gui, cli) or `draft_only` (mcp, agent_batch) |
| surfaces[].stale | object | `{code: "ws.service.stale", stored: false, retried: false, rebased: false}` (agent_batch: `{code: "base_moved", merged_draft: false, candidates_kept: true}`) |
| batch | object | `{snapshot: "immutable_base", writer: "single", order: "plan", on_base_moved: "no_merged_draft_candidates_kept"}` |

## Concurrent outcome (check only)
Per surface: stored (bool), error code; versions written on the branch; batch: base_moved, merged draft present, candidates kept.

The statement is never stored in a project; nothing replays it.
