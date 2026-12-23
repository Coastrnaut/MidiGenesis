# Contract: the run's own draft line (MG-4447)

## Service

- `createRunBranch(name, from, runId, caller)`: makes a draft line like `createBranch`, and writes `"run": runId` in its
  `branch.created` event.
  - Refused with `ws.service.not_permitted` unless the caller is the person in an interactive program (not a script, not
    a file import).
  - Refused with `ws.service.own_run` when `runId` is empty or longer than 64 bytes.
- `ChangeRequest::ownRun`:
  - With any kind other than agent_patch: `ws.service.own_run`.
  - With agent_patch: no effect unless the line is a draft, its mark equals `ownRun`, and its head is its fork point.
    Then the AI-notes rule (`ws.service.ai_notes_protected`) gives way for this one change. Every other check is
    unchanged.
- `checkAiChartNotes(base, proposed, kind, caller, ownRunsFirstSong = false)`: the exception holds only for agent_patch
  with `ownRunsFirstSong` true.

## Brief part (orchestration)

- `startRun` makes the line with `createRunBranch`.
- `prepareWrite` refuses with the service's code when the stand-in can't be stored on the run's line. There is then no
  prepared send: the panel shows "Write refused (code): message" and Send stays off.
- `sendWrite` refuses with the same codes before the sent event when the stand-in can't be stored any more. Nothing is
  sent or booked.
- Write's store names the run (`ownRun`).

## Unchanged

- Apply, Discard, the repair request, the empty-song path, the offline path.
- MG-3573's codes and messages, and its rule on the main line and on every other line.
