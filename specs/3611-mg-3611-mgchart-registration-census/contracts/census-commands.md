# Contract: census commands (test program `mg_core_tests catalog_metadata_tool`)

| Command | Reads | Writes | Exit | Output |
|---|---|---|---|---|
| `census-check ROOT` | ROOT/tests/catalog/fixtures.json, live registry | nothing | 0 when 0 removed, 0 duplicates and every policy ID registered; 1 otherwise | `census: H historical, R registered, added L, removed L, duplicates L, disabled L`; `census classes: profile N, action N, selector N, other N`; on success `census: H ids reconciled one-to-one, 0 duplicates`; on failure `census: FAILED` (and `census: policy id X has no registration` per missing policy ID) |
| `census-report ROOT OUT` | as above | OUT (TSV, header plus one row per ID) | 0 on write | `census report: N rows` |

Lists print `-` when empty. The CTest pass expression of `catalog.f04_census` is
`ids reconciled one-to-one, 0 duplicates`.
