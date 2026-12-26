# Data model: MG-4858

All names start with the login's record file name `midigenesis-claude-usage-state-v4-<16 hex>.json` ("R").

| File | Content |
|---|---|
| `claude-usage/R` | as MG-4198, plus optional `read_anew: true`: no send before a successful reading; optional `refused`: `weekly_until`, `five_hour_until` (seconds, 0 none) |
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
| refused limit with a reset time | per window the later reset time of both, kept in `refused` until then |
| `read_anew` | either |
