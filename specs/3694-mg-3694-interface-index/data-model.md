# Data model: MG-3694

## Index file (`mg.interface.index/1`)
`{"schema", "generated_by", "counts": {kind: n}, "rows": [row...]}`; rows sorted by kind, then program, then name (byte order).

## Row
| field | value |
|---|---|
| kind | cli, studio, mcp, mcp-route, ia, schema, matcher, sidecar, binding, trace |
| name | command words, tool name, IA id, schema id, or `mg.match/1 <mode>` |
| program | `midigenesis`, `midigenesis_ws` (cli); `midigenesis_ws studio` (studio); `main` or `review-stdio` (mcp, mcp-route); omitted otherwise |
| registry | audit, parity-map, chart-parity, ia-catalogue (via audit), matcher, source |
| owner | MG id in the ledger |
| spec_path | ledger spec_path of the owner, else its `specs/NNN-mg-XXX-*` folder |
| owner_source | map, registry, source-header, spec |
| support | supported, read-only, unsupported |
| reason | required when support is not supported |

Identity: (kind, program, name) is unique.

## Ownership map (`mg.interface.index.map/1`)
`{"schema", "comment", "families": {"<schema prefix>": "sidecar|binding|trace"}, "owners": {"<kind> <name>": "MG-n"},
"support": {"<kind> <name>": {"support": "read-only|unsupported", "reason": "..."}}}`. Keys use `<kind> <name>`; for
cli rows the name includes the program (`cli midigenesis lanes set`). Every key must match a row (else `MAP unknown`).
