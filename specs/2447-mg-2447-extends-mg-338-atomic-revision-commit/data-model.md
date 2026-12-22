# Data Model: MG-2447

No stored data changes. In-memory types only.

## LostSaveQuery

| Field | Meaning | Rule |
|-------|---------|------|
| branch | branch name or id the save targeted | must exist |
| baseToken | the revision token the save started from | parsed `RevisionToken` |
| intendedEnvelopeHash | envelope hash of the change the save submitted | 64 hex characters |

## LostSaveOutcome

`nothing_to_resolve` (status not failed) | `persisted` | `not_persisted` (head == base) | `diverged` (anything else).

## LostSaveResolution

| Field | Meaning |
|-------|---------|
| outcome | LostSaveOutcome |
| head | the stored head token that was read (absent for nothing_to_resolve) |
| statusChanged | true only for persisted |

## SaveView (extended)

`confirmedByReadBack` (bool, default false): true after a persisted resolution; cleared by the next `committed()`.

## State transitions

- failed --resolve(persisted)--> saved (token = head, confirmedByReadBack = true, commits + 1, failures unchanged)
- failed --resolve(not_persisted | diverged)--> failed (error unchanged)
- clean | pending | saving | saved --resolve--> unchanged (nothing_to_resolve)
