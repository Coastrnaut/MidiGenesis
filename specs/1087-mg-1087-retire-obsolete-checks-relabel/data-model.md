# Data Model: MG-1087

## Retirement table (`mg.r8.retirement/1`, tests/governance/retirement.json)
`{"schema", "note", "retired": [...], "relabels": [...]}`

### Retired row (sorted by test, unique)
| field | rule |
|---|---|
| test | `governance.*`, not registered |
| former_disposition | exactly `retire-candidate` |
| historical_paths | non-empty array of repository-relative paths (absence allowed) |
| protects | non-empty; `none` when purely historical |
| replacement | empty iff protects is `none`; else a registered `governance.*` test with disposition keep or migrate-to-typed-data, not itself retired, not the same test |
| approved | non-empty approval reference |
| retired_by | `MG-` id |

### Relabel row (sorted by from, unique)
| field | rule |
|---|---|
| from | old test name, not registered, not also retired |
| to | new test name, registered |
| reason | non-empty |
| relabelled_by | `MG-` id |

## Disposition table (MG-1004, read only)
A retired test or relabel `from` must have no row (STALE-DISPOSITION).
