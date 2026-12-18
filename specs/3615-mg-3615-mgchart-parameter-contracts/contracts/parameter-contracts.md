# Contract: parameter contract and effect file

Path: tests/catalog/parameter-contracts.tsv. Tab-separated, LF line endings, header row:

```
id	param	unit	min	max	default	integer	enabled	fp_min	fp_default	fp_max	effect
```

- One row per parameter of every registered strategy, sorted by id, parameters in registration order.
- Numbers use the shortest round-trip form of the C++ default stream.
- `effect` is one of: `changes output`, `no observable effect on the fixture`, `refused`, `disabled: not run`.
- Produced only by `catalog_verify_tool params - ROOT --write`; `catalog.f08_params` fails when it is stale.

Pass line of catalog.f08_params: `params: contracts agree across interfaces`.
Units: `paramUnit(strategy, param)` (catalog_metadata.h); unknown units read `unspecified`.
