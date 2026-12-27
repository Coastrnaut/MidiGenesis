# Contract: the studio command line's write check (MG-4113)

| Case | Before | `midigenesis_ws studio <write> --project DIR` | Bytes |
|------|--------|-----------------------------------------------|-------|
| intact, 1 version | - | stored; check read N1 objects | changed by the write only |
| intact, 200 versions | - | stored; check read N200 <= 1.2 x N1 | changed by the write only |
| older version damaged | `health` exit 5, problem named | stored (builds on the intact newest version) | changed by the write only |
| newest version damaged | `health` exit 5 | refused, exit 5, `ws.health.corrupt`, the damaged version named | unchanged |
| `--dry-run`, read commands | - | unchanged behaviour | unchanged |

The studio envelope gets no new field. Exit codes and error codes are the existing ones.
