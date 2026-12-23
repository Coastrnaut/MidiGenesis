# Specification Analysis Report: MG-3000

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | HIGH | spec.md US2 scenario 2; tasks.md T007, PF-2 | "A 16-bar song whose bars 9-16 have no notes" with no sections has a song length of 8 bars by FR-010 (last note end), so the key coverage would be 100%, not 50%. The planted case contradicts FR-010. | Give the planted song two sections A (bars 1-8) and B (bars 9-16, silent); the length is then 16 bars and B is "no notes". Same in T007 and PF-2. |
| F2 | Ambiguity | LOW | spec.md Edge Cases (empty song) | "every key stretch unknown" for a song with no notes and no sections, which has no stretches at all. | Say: no stretches without sections; with sections, each is "no notes". |
| F3 | Coverage | LOW | spec.md SC-003; tasks.md T012, T014 | "every existing part of the analysis output is unchanged" is covered by the existing analyze tests and the `--all` parity test, not by a new byte comparison of the default output. | Acceptable: T012 only adds a key; T014 keeps the parity test. Note it in T014. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs | Notes |
|-------------|-----------|----------|-------|
| FR-001 | yes | T005, T006 | |
| FR-002 | yes | T005, T006 | |
| FR-003 | yes | T007, T008 | |
| FR-004 | yes | T007, T008 | |
| FR-005 | yes | T009, T010 | |
| FR-006 | yes | T012, T014 | |
| FR-007 | yes | T012, T014, T016 | |
| FR-008 | yes | T013 | PF-1..PF-4 |
| FR-009 | yes | T015 | |
| FR-010 | yes | T002 | |
| SC-001 | yes | T005, T007, T009 | |
| SC-002 | yes | T013 | |
| SC-003 | yes | T014, T016 | F3 |

**Constitution alignment**: no conflict (Qt-free core, offline, deterministic, conventions stated, made-up fixtures).

**Unmapped tasks**: none (T001, T003, T004, T011 are setup and output for all stories).

**Metrics**: 10 FR + 3 SC; 16 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0.

**Resolution**: F1 and F2 fixed in spec.md and tasks.md in the commit that adds this report; F3 noted in T014.
