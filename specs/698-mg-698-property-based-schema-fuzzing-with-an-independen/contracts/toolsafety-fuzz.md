# Contract: studio toolsafety fuzz (MG-698)

`studio toolsafety fuzz [--tools all|<name,...>] [--per-tool N] [--seed S] [--json]` (song optional; in process).

| params | result | exits |
|---|---|---|
| tools (default all), per_tool (1..1000, default 200), seed (default 20261203) | mg.toolsafety.fuzz v1, outcome pass or disagreement | 0, 1, 2 |

Unknown tool: `studio.usage.tools` (2); per_tool out of range: `studio.usage.per_tool` (2).
