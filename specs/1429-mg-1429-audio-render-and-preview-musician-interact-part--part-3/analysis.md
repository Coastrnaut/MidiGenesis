# Specification Analysis Report: MG-1429

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| C1 | Coverage | MEDIUM | spec FR-008, tasks T006 | FR-008 (reason names the spelling) and FR-003 had no assertion | T006 now asserts both when a non-default spelling was used |
| U1 | Underspecification | LOW | spec US1 scenario 2 | Which spelling loads depends on the machine's code page and 8.3 setting | Accepted: the test asserts "some lossless spelling loaded and the renderer used it"; the encoding failure is made deterministic with the mock (T009) |

**Coverage**: FR-001 T004,T005 · FR-002 T003 · FR-003 T005,T006 · FR-004 T008,T009 · FR-005 T009 (missing comes from the unchanged inspection) ·
FR-006 T005 · FR-007 plan constraint (no task needed) · FR-008 T005,T006 · SC-001 T006,T007 · SC-002 T009 · SC-003 T010.

**Constitution**: no conflicts (Qt-free core untouched, offline, fallback announced, substitute evidence only).

**Metrics**: 8 FR, 3 SC, 10 tasks, coverage 100%, ambiguities 0 open, duplications 0, critical 0.
