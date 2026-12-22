# Contract: take history (MG-2470)

## Core (Qt-free)
`Result<TakeHistory> readTakeHistory(WorkspaceStore& store, const TaskId& task)`; read-only.
Errors: `ws.take_history.not_found`, `ws.store.*`. Per-chain problems are reported inside the result
(`ws.take_history.inconsistent`, `ws.take_history.damaged_chain`), never as a thrown error.

## Command line
`midigenesis_ws ws take-history <project> --task <task-id> [--json]`
- Exit 0 with the history; refusal exit codes as the other `ws` read verbs (`refuse`).
- Text: one line per take: `chain N take K <attempt> <outcome> class=<c> decision=<d> counted=<micros> retry_of=<id|->
  by=<actor>`, then `candidate <id> proposal <state>` or `no candidate`.
- JSON: `{"schema":"mg.take_history/1","ok":true,"task":...,"chains":[{"takes":[...],"candidate":...,"proposal":...,
  "inconsistent":false}],"truncated":0}`.
- Never prints prompts, responses, keys, credentials or file paths.
