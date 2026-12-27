# Contract: recovery times and post-resume checkpoint (MG-2454)

## scanRecovery(service, branch, knownHead)
- `headTime == head.revision.createdAt`.
- With a latest checkpoint C: `draftAge->draftTime == C.createdAt`; `seconds == (C.createdAt.ms - headTime.ms) / 1000`
  (truncated); `cls` newer if seconds > 0, older if < 0, same if 0.
- `restoredItems` = one entry per key of C's draft bundle: `{key, C.id, C.createdAt}`; a non-bundle draft or no draft
  gives an empty list.
- Without a checkpoint: `draftAge` empty and `restoredItems` empty; condition and reasons unchanged.
- Read-only; no write, no provider, no network (unchanged).

## PauseControl::resume(session, actor)
- Preconditions and refusals unchanged (orch.pause.not_permitted, ws.service.read_only, orch.session.closed,
  orch.pause.running); none of them writes a checkpoint.
- On success: after requeueing, one checkpoint `{branch of the session, reason stage, draft = latest checkpoint's draft
  text (or none), actor user}` is written; `report.checkpoint` holds its id; it is the branch's latest checkpoint.
- Checkpoint failure: the resume returns that error and no `session.resumed` event is appended.

## Tests
| Test | Program mode | Planted case run inside that mode, must be rejected |
|------|--------------|-------------------------------------|
| backlog.r8_181.ac01 | `ac01` | `planted-no-draft-time` |
| backlog.r8_181.ac02 | `ac02` | `planted-no-item-time` |
| backlog.r8_181.ac03 | `ac03` | `planted-no-resume-checkpoint` |
