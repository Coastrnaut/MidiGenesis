# Data model

No stored form changes, apart from three new optional fields (`key`, `key_worst_usd`, `key_missing_usd`) and two new kinds of line (`key_missing`, `key_booked`) in the paid client's spend file ([contract](contracts/booking-and-refusals.md)). The key ring file, the journal and the workspace keep their formats. Readers of the spend file pass over kinds of line that they don't know.

| Thing | Where | Change |
|---|---|---|
| Held key ring | memory | new: the lock of one key ring file together with the list read under it. The lock ends with it |
| Followed file of a session | memory | new: the path and the longest wait. Empty: as before |
| Why a session stopped | memory | new: the error of a step that couldn't start (busy, older copy, unreadable). Set once; every further request gets it |
| `PauseResolution.prices` | memory | new, last field: the prices of today. Empty: none known |
| Result line of the paid client | `wire.jsonl` and the spend file | new optional field `price_unknown`: true. The name is in `response_model` already (empty: none was given). Readers ignore fields they don't know |
| The command line may use Claude | memory of one run | new: decided in the record check, read by the check of the money lock |
| The run was stopped by another model's answer | memory of one run | new: set when the answer is booked, asked before every request, exit 3 at the end |
| Missing amount | spend file of a share | new: `key_missing_usd` in the result line, and the same amount in a `key_missing` line for the first version of this feature, until `key_booked` lines with the same id hold as much |
| The request under way on a key | memory of the thread that sends it | new: the key's name and what is reserved on it; ends with the request |

## Steps of a change to the key ring file

free -> held (waits at most 5 s; else `keyring.ledger_busy`, or `keyring.lock_failed`) -> read (else its reading error) -> compared, only for a session (else `keyring.ledger_changed`) -> changed (else the rule's own error) -> written (else `keyring.ledger_write`) -> free

At every "else" the file is as it was.

## Steps of an answer that cost more than was reserved

request line with the key and its reservation -> sent -> answered -> journal -> result line with the full cost and the missing part -> key ring file changed (else the run stops; the line stays) -> `key_booked` line

At the next start of a paid run: each missing part that no `key_booked` line holds -> key ring file changed (else exit 3) -> `key_booked` line
