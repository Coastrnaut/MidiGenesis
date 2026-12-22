# Data model: MG-1786

## Production tree comparison
| Field | Rule |
|---|---|
| relative path | under `song/`, forward slashes, sorted |
| sha256 | of the file bytes |
| verdict | equal when both lists are equal; otherwise the first differing path is named |

## Parity entry (existing schema `mg.cli_parity.map/1`)
| Field | Change |
|---|---|
| kind | divergent (split a), seam (split b) |
| reason | corrected in split a; required while divergent |
| gui[].calls | gains `defaultProductionOptions(` in split b |
