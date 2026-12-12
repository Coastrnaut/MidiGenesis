# Findings: MG-1092 (for F08 and the owning areas)

| # | Area | Finding | Evidence | Map row |
|---|------|---------|----------|---------|
| 1 | project save (`src/core/project.cpp`, io.backup mapping) | When the target is a folder, `saveProject` fails with `io.backup` and replaces the shared writer's message (which names the path) with "cannot create backup; original preserved": the person is not told which file failed. The folder and the original are left unchanged (checked). | `core.r8_reliability_write_real` prints `FINDING write_message project save, target is a folder io.backup message names no path` | F40-19 (gap) |

Proposed change (F08): keep the writer's message (path and system text) when mapping `io.backup`, as the other codes do.
Acceptance: `core.r8_reliability_write_real` prints no FINDING line and the exemption in `tests/reliability/rel_write.cpp`
is removed with F40-19 turned covered.

No other defect was found: crash rounds (20 of 20 on the last acknowledged or the next revision), races (200 of 200
rounds with one winner each, service and queue), injected writer faults (5 of 5 typed codes, old bytes kept, no
temporary file left), malformed inputs (0 untyped refusals, 0 over the 2000 ms bound) and process cases (lock free
after a kill, TEMP unchanged after 20 runs).
