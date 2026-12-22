# Data model: MG-2720

## LocatedConstraint (existing, MG-682) - JSON form
| field | type | rule |
|---|---|---|
| track | string | a track name of the realised song |
| from_bar, to_bar | integer | 1 <= from_bar <= to_bar, inside the plan |
| kind | string | max_pitch, min_pitch, note_count |
| bound | integer | 0..127, pitch kinds |
| lo, hi | integer | 0 <= lo <= hi, note_count |
Unknown fields are refused (`studio.parse.constraint`).

## ArmRecord (existing) - addition
- `best`: optional MGL project (plan + song) of the best accepted candidate, or the initial realisation; absent when
  the arm failed before realising. Not serialised.

## Revise run
| field | source |
|---|---|
| run | N of `auto/revise-N` |
| branch | `auto/revise-N` (draft, from main) |
| revision | workspace revision id of the committed version |
| arm | located_repair or resample |
| budget, evaluations | record |
| initial_distance, final_distance, satisfied | record |
| improved | final_distance < initial_distance |
| cost_micros | 0 |
| record | ArmRecord::json() |
| record_sha256 | sha256 of record.dump() |

State: none -> branch created -> one version committed. A refusal before the branch leaves nothing.
