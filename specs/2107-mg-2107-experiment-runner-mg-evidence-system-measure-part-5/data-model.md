# Data model: Region Lock panel and studio lock CLI agree (MG-2107)

## Region lock (stored, unchanged)

id (rlN), scope (section|track|chord|note|range), start/end ticks, tracks, kinds, reason.

## Compared state (golden)

One line per stored region lock, in stored order: `id|scope|start|end|tracks(comma)|kinds(comma)|reason`, joined with LF.

## Request mapping (CLI → core)

| CLI | RegionLockRequest |
|---|---|
| `--scope S` (default range) | scope |
| `--section LABEL` (scope section) | section = index found by the `--kind section` lookup (repeated labels: `Label, bar N`) |
| `--start-bar A --end-bar B` (other scopes) | startBar = A, endBar = B (0-based, end exclusive) |
| `--tracks ID,...` | tracks (required for track and note; optional for range; refused for section and chord) |
| `--reason TEXT` | reason |

Panel bars N..M (1-based, inclusive) equal `--start-bar N-1 --end-bar M`.
