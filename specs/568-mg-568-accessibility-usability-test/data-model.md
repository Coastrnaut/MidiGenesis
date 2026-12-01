# Data model: MG-568

## Journey step (in memory, JSON report)

| Field | Type | Rule |
|---|---|---|
| shell | string | `classic` or `studio2` |
| id | string | `KJ-01`..`KJ-21`, unique per shell |
| ref | string | journey reference: W1, W3, NR2, NR5 |
| keys | string | keys pressed, in words |
| ok | bool | result |
| detail | string | what was observed; "blocked by KJ-nn" when a prerequisite failed |

## Failure register entry (Markdown table row)

| Field | Rule |
|---|---|
| ID | `KJ-F<n>`, unique |
| Shell | `classic` or `studio2` |
| Step | a catalogue step ID |
| Observed | non-empty text |
| Owner feature | `MG-NNN` |
| Status | `open` (expected to fail now) or `closed` (fixed; kept for history) |

Transitions: new failure → add `open` row; fixed → set `closed` (the test fails until this is done).

## Owner check (Markdown table row)

ID (KB1, NR1..NR5, HC1..HC3, FP1), what, how, evidence class `owner-walkthrough`, status `pending` |
`performed (see records/<file>)` | `not performed (reason)`.
