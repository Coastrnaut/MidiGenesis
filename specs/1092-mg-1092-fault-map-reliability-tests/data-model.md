# Data model: MG-1092

## Fault map row (`tests/reliability/fault-map.tsv`, tab-separated, header line first)
| Column | Rule |
|---|---|
| id | `F40-<nn>` or `R3-<nn>`; unique |
| fault | short text |
| component | short text (writer, workspace service, SMF reader, ...) |
| acceptance | `R8F40-AC01..AC04`, `R8F40-MAL`, `R8F40-PROC`, or a source id such as `MG-563` |
| tests | `;`-separated CTest names; may be empty only when status is not `covered` |
| status | `covered` / `gap` / `not_applicable` |
| reason | required (non-empty) unless status is `covered` |
| review | `pending` or `confirmed:<reviewer>` |

Required covered ids: R8F40-AC01, R8F40-AC02, R8F40-AC03, R8F40-MAL, R8F40-PROC (MG-1093 adds R8F40-AC04).

## Case result line
`reliability_check <case>: OK` plus count lines (`rounds=`, `files=`, `inputs=`, `typed_errors=`, `valid=`,
`slowest_ms=`, `seed=`; the crash cases also print `last_ack_sha=` and `file_sha=` per round). A failing check prints `FAIL: <what>`; a skipped case prints `SKIPPED: <reason>` and does not
print OK.

## Revision report (crash child stdout)
`ACK <k> <sha256 of projectText(rev k)>` after each successful save; `READY <dir>` in paused mode.
