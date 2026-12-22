# Analysis: MG-1978 (2026-12-22)

| ID | Category | Severity | Summary | Resolution |
|----|----------|----------|---------|------------|
| I1 | Inconsistency | HIGH | the length was computed at the plan's TEMPO even when the brief's tempo is kept, so the notice would not match the song made | spec edge case added; T006 computes on the kept first tempo/metre; case kept_tempo in T010; plan note |
| C1 | Coverage | MEDIUM | SC-001 names the CLI, but no task tested the CLI studio JSON | T009b adds a case to core.r6_studio_song_flow; regex updated |
| I2 | Inconsistency | LOW | quickstart regex differed from the tasks regex | aligned |

Coverage after fixes: FR-001..FR-007 and SC-001..SC-003 each have tasks (17 tasks). Constitution: no conflict (Qt-free
core, mock replies only, optional stored key, stable code). Critical: 0. Open after fixes: 0.
