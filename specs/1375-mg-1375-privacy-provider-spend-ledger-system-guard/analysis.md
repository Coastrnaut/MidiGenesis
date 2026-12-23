# Analysis: MG-1375

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | plan.md Source Code | listed a CMakeLists.txt edit for the new source, but mg_core sources are globbed (src/CMakeLists.txt:16-38) | removed; Structure Decision says re-run the preset only (fixed) |
| I2 | Inconsistency | LOW | spec US1 sc.1 / FR-003 vs data-model.md message | the message named only the projected total, the spec asks for total so far, next estimate and limit | message text names all three (fixed) |
| U1 | Underspecification | LOW | tasks T013 | the ac02 row runs a program registered in tests/workspace/CMakeLists.txt from tests/privacy_provider.cmake | allowed: rows call `mg_core_tests <program>`; no change |

Coverage: 9 FR, 5 SC, 15 tasks; every FR and SC has at least one task (FR-001..004 → T002-T007; FR-005 → T008, T013;
FR-006..008 → T009-T012; FR-009 → T007, T011, T012; SC-001..005 → T007, T008, T011, T012). Constitution: clean (Qt-free
core, stop before send, no resend or switch, read-only report, no migration). Critical: 0. Duplications: 0.
Ambiguities: 0. After the fixes: 0 open findings.
