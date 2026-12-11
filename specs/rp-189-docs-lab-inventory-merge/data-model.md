# Data model: RP-189

## InventoryRow (one per in-scope file; `docs/lab/research-review-audit/rp-189/inventory.tsv`)

| Field | Values | Rule |
|---|---|---|
| path | repository path | from the D1 listing; unique |
| ext | file extension or `(none)` | |
| owner | research, engineering, shared, owner | research.md D4 |
| class | registered, frozen, parked, living, dated-record, data, generated | spec Terms; D2 |
| protected_reason | text or empty | non-empty exactly when class is registered, frozen or parked |
| code_readers | integer | D3 |
| doc_readers | integer | D3 |
| code_reader_paths | up to five paths, `;`-separated | D3 |
| target | T1..T11, R1..R8, engineering, owner, none | D4 / a9 |
| action | keep, keep-protected, merge, retire-after-X06, engineering-decides, owner-decides | D4 / a9 |
| rule | short plain-English rule name | which D4 row or a9 section gave the target |

Validation: registered or parked rows always have action keep-protected or keep; frozen rows keep-protected, except a9
Q10-Q14 hash-pinned working files (action retire-after-X06, note "after X06 plus amendment, bytes at named commit").

## RegistrationList (`registration-paths.txt`)

Repository paths (in and out of scope), one per line, header with walk commit and count.

## MergeMap (`merge-map.md`)

Counts table, the 19 research files, folder rules (D4), parked records, protected list, reviews.md 21-22
dispositions, a9 differences, RP-233 hand-over note.
