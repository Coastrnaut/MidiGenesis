# Data model: MG-2673

## ArcBaseline (mg_core, extended)
- `bestOrder`: list of album positions (0-based) of the first compared order reaching `bestScore`; empty when no order
  was compared or no profile was chosen. Not part of the core arc JSON.

## result.suggestion (CLI output, only with `--suggest-order` and a scored report with orders > 0)
| field | type | rule |
|---|---|---|
| `order` | array of track ids | `bestOrder` mapped to the album's track ids |
| `score` | integer >= 0 | equals `result.arc.best_score` |
| `applied` | boolean | always false |
| `same_as_album` | boolean | true when `order` equals `result.order` |
| `statement` | string | advisory text; for `sampled` names "best of the sampled orders" |

Validation: absent for `no_profile_chosen`, refusals, and 0 orders.
