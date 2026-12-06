# Contract: studio toolsafety propose-only (MG-699)

`studio toolsafety propose-only --role <role>|all [--json]` (song optional; in process; no provider).

| params | result | exits |
|---|---|---|
| role (string, default all) | mg.toolsafety.propose_only v1 report, `outcome` pass or violation | 0, 1, 2 |

Unknown role: `studio.usage.role` (2). A violation is a verdict (exit 0, outcome `violation`).
