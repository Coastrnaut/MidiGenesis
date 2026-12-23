# Analysis: MG-4158 (spec, plan, tasks), 2026-12-22

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec FR-009; tasks T005 | The plan state of the draft (detached after a hand edit) is built in T008 but no test reads it | In T005 also compare the draft's plan state with main's (main is detached after the edit) |
| C2 | Coverage | LOW | spec US4 s3 (tempo or metre); T012 | The timeline-mismatch refusal has no CLI test: no command changes a song's tempo without its plan, so the case is reachable only through a stored song; the core start check is tested in T004's file | Add a core case to revision_arms_check.cpp (start score with another tempo -> revision.start_mismatch) |
| C3 | Coverage | LOW | spec FR-008 (main moved meanwhile) | One CLI process cannot move main between its own read and write; the guarantee comes from creating the draft from the read revision id | Name it in the converge table as met by design (studio_auto.cpp), not by a test |
| U1 | Underspecification | LOW | tasks T010 | "pad_bass_guard on" needs a way to set the setting on main | Use `import --pad-bass-guard on` if the import offers it, else `studio edit` of metadata; name the route in the test |

No constitution conflict (Qt-free core, offline, nothing written before checks). No duplication, no placeholder.

## Coverage

| Requirement | Tasks | Test |
|---|---|---|
| FR-001 start from main | T006, T008 | ac01, ac02 |
| FR-002 only the located part | T006, T007 | ac01 (both arms) |
| FR-003 initial distance on the start | T006 | ac02 |
| FR-004 locked rounds refused, other locks no block | T011 | ac03 |
| FR-005 refusals before any write | T013, T014 | ac04 (+ C2 core case) |
| FR-006 one behaviour, MG-682 input | T004 | core.r6_revision_arms |
| FR-007 start_revision | T008, T015 | ac01 |
| FR-008 draft from that version | T008 | by design (C3) |
| FR-009 plan state kept | T008 | ac01 (C1) |
| SC-001 (AC-1) | T005 | ac01 |
| SC-002 (AC-2) | T009 | ac02 |
| SC-003 (AC-3) | T010 | ac03 |
| SC-004 (AC-4) | T012 | ac04 |
| SC-005 planted faults | T005, T009, T010, T012 | each mode |
| SC-006 kept tests | T016 | core.r6_revision_arms, backlog.r8_447.ac01/02 |
| AC-5 no option | T004, T006 | core.r6_revision_arms (no option exists in the CLI schema) |

Metrics: 9 FR, 6 SC, 5 AC; 16 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

Next: implement, folding C1, C2 and U1 into T005, T004 and T010.
