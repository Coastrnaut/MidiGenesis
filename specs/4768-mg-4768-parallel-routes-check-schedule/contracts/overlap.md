# Contract: refusal of overlapping role tasks (MG-4768)

| Route | When | Answer | Calls |
|---|---|---|---|
| `runParallelBatch` | after workers, duplicate, unknown key, missing work, dependent | `orch.schedule.overlap` | 0 |
| `runFullSongWorkflow` | after the plan, before the skeleton draft | `orch.schedule.overlap` | 0, no draft |
| `runConcurrentRealisation` | through `runParallelBatch` | `orch.schedule.overlap` | 0 |

Message (MG-1259, unchanged): "<role> (<task>) and <role> (<task>) both write <parts>, bars <a>-<b>".

- Only writing jobs (`JobKind::Generation`) count.
- A scope with bars below 1 or in the wrong order gives `orch.schedule.scope`.
- `midigenesis_ws compose` and the tool `song.compose_draft` hand the answer on like every other refusal of the workflow.
