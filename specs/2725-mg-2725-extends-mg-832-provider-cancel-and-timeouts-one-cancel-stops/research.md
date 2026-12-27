# Research: MG-2725 cancel aftermath

## R1 - Note diff source

- **Decision**: reuse `orch::diffNotes` (MG-498, include/midigenesis/orchestration/candidate_note_diff.h:50) and copy
  each `LabelledNoteChange` into a compact round entry (kind, track, bar, beat, pitch before/after, changed fields with
  before/after values), first 64 in its order.
- **Rationale**: the candidate diff and the round diff can never disagree; MG-498 already orders by song position.
- **Alternatives**: a new diff over `mgl::Transaction` ops (rejected: two diff rules); storing the full MG-498 text
  (rejected: unbounded, text not data).

## R2 - Rendered change

- **Decision**: fingerprint = `sha256Hex` of `writeSmf(compositionToSmf(score))` (midi/smf.h:73/141, default V3) for
  the evaluated-on version and the evaluated revision.
- **Rationale**: the same bytes the person exports; deterministic; no audio needed.
- **Alternatives**: audio render hash (rejected: needs a synthesizer, not deterministic across platforms); comparing
  `mgl::revisionOf` (rejected: it changes for edits that render identically, which is exactly what AC-1 must expose).

## R3 - Record compatibility

- **Decision**: optional JSON keys in `mg.critique.round/1`, written only when present; reader tolerates absence.
- **Rationale**: MG-2301 set this precedent (`exceptions`); the replay check reads only patch and `revision_after`.
- **Alternatives**: `mg.critique.round/2` (rejected: forces a reader fork and fixture updates for no gain).

## R4 - What proves an uncertain call's outcome

- **Decision**: only this workspace's request journal entry linked through `JournalEntry.providerAttempt`: a committed
  receipt proves completed; an intent never dispatched proves not sent. Nothing else counts.
- **Rationale**: the receipt is committed in the same transaction as the candidate (MG-339), and a dispatch permit
  exists only after a committed dispatch mark, so both are durable proof. Providers offer no request lookup, and asking
  would be an outbound call.
- **Alternatives**: provider request-id lookup (rejected: outbound, not offered by the adapters); time-based guess
  (rejected: not proof).

## R5 - Changing a settled attempt

- **Decision**: a dedicated `verifyUncertain` path may move `Uncertain` → `Completed`/`FailedUnsent` with an event;
  `settle()` keeps refusing settled attempts.
- **Rationale**: keeps the MG-485 invariant for every ordinary writer and makes the one exception auditable.
- **Alternatives**: a new state `reconciled` (rejected: every reader and sumUsage would need it; the event already
  records the reconciliation).

## R6 - Mute timing

- **Decision**: test-only proof first; product change only if the test finds a write held across a send.
- **Rationale**: provider sends run outside store transactions by design (MG-339 dispatch takes a permit after the
  commit); the residual is the missing test.
- **Alternatives**: a GUI timing test (split: studio window slot).
