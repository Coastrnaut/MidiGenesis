# Analyze report: MG-1029

Run of /speckit-analyze (Skill tool) over spec.md, plan.md, tasks.md and the constitution, 2026-12-09, after the G6
merge (237f2df88). Fixes were applied in the same commit where the disposition says "fixed".

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks.md T012 | "Scratch build" for the missing-include negative was undefined | fixed: T016 builds once after the move before the include fixes and records the failure; T012 records the module-edge negative from its self-test |
| I1 | Inconsistency | MEDIUM | tasks.md T009, spec FR-013 | MG-1018 arrived with the G6 merge: the embed is now one `mg_embed_resources(TARGET mg_core ...)` block reading `resources/MANIFEST.json`, not the three docs/lab blocks the input described | fixed: T009 names the new block; FR-013 wording still holds (embed inputs untouched) |
| A1 | Ambiguity | LOW | research.md R1 | The cycle list mixed direct and indirect loops (one "via" item) | fixed: direct cycles listed; the table of T007 is authoritative |
| D1 | Dependency | HIGH | spec Assumptions, tasks gate | MG-1009 implementation (baseline driver) is not on the branch after the G6 merge (aff950904 not an ancestor of HEAD) | kept as a stated prerequisite: implementation does not start until the lead merges it; reported to the lead |
| C1 | Coverage | LOW | spec SC-001 | "same member count" relies on T010's member list | kept (T010 covers it) |
| R1 | Risk | MEDIUM | research R2 | CMake may not place `$<TARGET_OBJECTS>` at the listed position in the archive command | kept: T010 checks member order before any move and stops with the fallback of R2 |

No CRITICAL findings. Constitution alignment: Qt-free closure unchanged and checked; byte proof and test-first
ordering; timing never estimated.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T009, T010 |
| FR-002 | T010, T018 |
| FR-003 | T011, T018 |
| FR-004 | T005, T007, T008, T012 |
| FR-005 | T014, T015 |
| FR-006 | T013, T019 |
| FR-007 | T013, T017 |
| FR-008 | T006, T007, T008, T019 |
| FR-009 | T021, T022, T023 |
| FR-010 | T003, T020, T023 |
| FR-011 | T019 |
| FR-012 | T024 |
| FR-013 | T009 |
| FR-014 | T026 |
| SC-001..SC-007 | T010, T011, T018, T019, T020, T022, T023, T025 |

Metrics: 14 FR, 7 SC, 27 tasks, coverage 100%, ambiguities 1 (fixed), duplications 0, critical 0.
