# Analysis: MG-1290 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | HIGH | plan Design CLI; contract; T005 | `studio.consent.not_imported` would fall under the `studio.consent.*` pattern (src/cli/studio/studio_core.cpp:147, 182), which maps to exit 8 "consent required before a provider may be contacted". That reads a rights refusal as missing send consent, the mixing this feature forbids | Fixed: the CLI code is `studio.rights.not_imported`, with an exact entry mapping it to kExitRefused (7) in the studio_core.cpp table (new task T006a) |
| E1 | Coverage | MEDIUM | spec Edge Cases (re-import under a new project id); T009 | No test step for "no inherited answer" | Fixed: T009 adds a second song with the same origin and a new project id that reads `not_answered` |
| C1 | Coverage | LOW | FR-009 | No own task; covered by T009/T010 (scratch store, no credentials) and the plan's constitution check | Recorded |

Coverage: FR-001 T001-T003; FR-002 T003/T005; FR-003 T003/T004/T009; FR-004 T008; FR-005 T008/T009 (F1); FR-006
T005/T006; FR-007 T011-T013 (split); FR-008 T002/T009; FR-009 T009/T010; FR-010 T009/T010. SC-001..004 T009.
10 FR, 14 tasks, 100% covered, 0 critical after fixes, 0 duplicates. Constitution: Qt-free core kept (the CLI reads
the origin); no conflict.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| E1 | Coverage | MEDIUM | FR-007 last sentence, T013 | "A kept yes must not stand in for the question at the next send" had no test | T013 and `test_send_rights` ask a second time after a kept yes |

10 FR, 4 SC, 15 tasks, 0 critical, 0 unmapped tasks.
