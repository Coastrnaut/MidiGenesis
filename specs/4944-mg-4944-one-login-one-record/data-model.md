# Data model: MG-4944

| Name | Made from |
|---|---|
| login key | sha256 of `claude-config:` and the login's text; `default` for the default folder (as before) |
| earlier key | the same from one spelling; only read |
| `R` (record of MG-4858) | the first 16 digits of the login key |
| `R.taken-<8 hex>` | the place: the folder's path for the login's own key (as MG-4858); the folder's path, `|` and the earlier key for an earlier one |
| `claude-usage-used-<16 hex>` | written for the login key; read for the earlier keys too |

Merging several records: MG-4858's table, one after the other. The order does not change which value is stricter.
