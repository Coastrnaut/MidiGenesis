# Data model: MG-4447

## Run's own draft line (mark)

| Field | Where | Rule |
|---|---|---|
| `run` | payload of the line's `branch.created` event | the run id (`run_...` as `newRunId` makes it); written only by `createRunBranch` for a draft made by the person in an interactive program; never changed or added later |

Lifecycle: made with the line at `startRun` → holds only the copy (head = fork point) → the run's song is stored (head moves;
the exception no longer applies) → archived or kept as today.

## ChangeRequest.ownRun (never stored)

| Field | Type | Rule |
|---|---|---|
| `ownRun` | optional run id | kind agent_patch only (`ws.service.own_run` otherwise); counts only when the line is a draft, its mark equals `ownRun`, and its head is its fork point; otherwise the AI-notes rule applies as today |

## Stand-in song (never stored)

An empty score with the run's writer in `mgchart.writer`, staged with `WorkspaceService::stage` as the run's own store.
Used before the Write request is shown and right before it is sent.
