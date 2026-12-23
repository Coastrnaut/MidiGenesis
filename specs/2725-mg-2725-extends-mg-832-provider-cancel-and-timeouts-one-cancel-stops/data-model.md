# Data model: MG-2725

## RoundNoteChange (in CritiqueRoundRecord.noteDiff)

| Field | Type | Rule |
|---|---|---|
| kind | `added` \| `removed` \| `modified` | from MG-498 `roll::ChangeKind` |
| track | string ≤ 64 | shown track name (MG-498) |
| bar, beat | int ≥ 1 | onset of the shown side (MG-498) |
| fields | list of `track` \| `start` \| `pitch` \| `duration` \| `velocity` | modified only, enum order |
| before, after | optional {start, duration, velocity, pitch} | ticks / 1..127 / 0..127 |

## RoundNoteDiff

| Field | Type | Rule |
|---|---|---|
| changes | list ≤ 64 RoundNoteChange | MG-498 order |
| cut | bool | true when added + removed + modified > 64 |
| added, removed, modified | int | equal to the record's notesAdded/notesRemoved/notesModified |

## RoundRenderedChange

| Field | Type | Rule |
|---|---|---|
| beforeHash, afterHash | 64 lowercase hex or "" | SHA-256 of the exported MIDI bytes (JSON `before_sha256`, `after_sha256`) |
| changed | bool | beforeHash != afterHash |
| error | string | "" or a code (`orch.critique.render`); when set, hashes are "" and changed is false, shown as "not rendered" |

## CritiqueRoundRecord additions

- `revisionCount`: optional int ≥ 0 = kept rounds up to and including this one (absent = old record).
- `noteDiff`: optional RoundNoteDiff; `renderedChange`: optional RoundRenderedChange.
- JSON keys `revision_count`, `note_diff`, `rendered_change` only when present.

## Reconciliation (ledger)

State transitions (only through `verifyUncertain`):

```text
uncertain --(linked journal receipt committed)--> completed   (usage from journal AttemptRecord.usage; cost unknown -> reservation)
uncertain --(linked journal attempt still intent, never dispatched)--> failed_unsent   (charge released)
uncertain --(anything else)--> uncertain   (held for the person)
```

Event `budget.attempt_reconciled`, subject = provider attempt id, payload:
`{"from":"uncertain","to":"completed|failed_unsent","proof":"receipt|never_dispatched","journal_attempt":"<id>","actor":"system","invoked_by":"user|system"}`. The reconciliation itself is always `system` (it records proof, no
choice); `invoked_by` names who started the verification.

## VerifyReport

| Field | Type |
|---|---|
| reconciledCompleted, reconciledUnsent | list of provider attempt ids |
| held | list of {attempt id, reason sentence, mock flag} |
| sent | always 0 (asserted by tests via the scripted provider count) |
