# Data model: MG-2901

Nothing stored changes.

## Decided draft (worked out)

| Field | Meaning |
|---|---|
| draft | the draft or candidate version that was taken |
| version | the version of the song that took it |
| replaced | the version that it replaced |
| branch | the branch of that version |
| at | when it was stored |
| whole | false when only chosen parts were taken in Candidate decisions |

## Status of a session row when a saved session is opened

| Saved status | Fact | Shown status |
|---|---|---|
| staged, restaged | its draft was taken on this branch | applied |
| staged, restaged | its draft is rejected now (MG-2900), wherever that was decided | rejected |
| staged, restaged | another waiting draft of the session was taken by a version newer than the one it was made on | withdrawn |
| staged, restaged | an approval that names no draft replaced the version it was made on | unknown |
| staged, restaged | none of these | unchanged |
| any other | - | unchanged |

The first fact that holds decides, in this order.

## Status of a proposal in `studio proposals`

A staged proposal whose candidate was taken (whole, or by a promotion limited to tracks or bars) is accepted; `accepted_revision` names the
version and `at` its time. A stored decision is never changed.
