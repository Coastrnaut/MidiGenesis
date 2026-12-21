# Analysis (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Location | Summary | Result |
|----|----------|----------|----------|---------|--------|
| I1 | Inconsistency | MEDIUM | contracts/check-archive.md | a take file of a later version was both a refusal (`ws.archive.version`) and a problem (`take.version`) | only the refusal is kept |
| O1 | Order | LOW | tasks.md | story 1 is built last although it is P1 | kept: its command prints what the others find |

FR-001 to FR-010 and SC-001 to SC-005 each have a task (10 of 10, 5 of 5). No constitution conflict, no unmapped task, no
open question.
