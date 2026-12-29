# Data model: MG-4858

All names start with the login's record file name `midigenesis-claude-usage-state-v4-<16 hex>.json` ("R").

| File | Content |
|---|---|
| `claude-usage/R` | as MG-4198, plus optional `read_anew: true`: no send before a successful reading; optional `refused` with `weekly` and `five_hour`, each `{from, until}` in seconds: readings from `from` on count, `until` is the reset time (0 = not known) |
| `claude-usage/R.stop`, `.extra-usage`, `.invalid` | as MG-4198 and MG-4108 |
| `claude-usage/R.taken-<8 hex of the old folder>` | `mg.cli_usage_taken/1`: `print` (sha256 of the old record and notes), `stop_at`, `stop_lane` |
| `claude-usage-used-<16 hex>` (beside the folder) | one line; its presence says that the login had a record |

Old place, in this order: `R`; without it `midigenesis-claude-usage-shared-v3.json` when it names this login; `R.stop` and `R.extra-usage` in any case.
Order of writing at a start: used mark, then `R`.

Stricter value of each field when two records meet:

| Field | Result |
|---|---|
| extra usage | the later time |
| stop | either; both: the earlier one |
| failed readings in a row | the longer row; the running number is the higher one |
| next reading due, last failure | the later |
| started reading | that of the new place only |
| figures | those of the new place; from the old place only a refused limit, by the usual rule (newest source time) |
| refused limit | per window the later `until` (0 = not known is the latest) and the later `from`; one that comes from the old place gets the time of the takeover as `from`, unless our record holds that limit already since a later time (a repeated look never moves it) |
| `read_anew` | either |

A refused limit is set by a refused reading or reply (`from` = one second after it; `until` at most one window after it). It ends at `until`, or when a reading by the program from `from` on, or a later reply's own figures,
shows its window below 100%; a reading without a figure for that window ends it only when the whole window has passed. A record without `refused` (earlier version) gets it from its
refused reading; that has one reset time, so with both windows refused both are "not known".
