# Specification Analysis Report: MG-3462

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | plan.md Test design; tasks.md T002 | midigenesis_visualhost exists only when MIDIGENESIS_BUILD_QT is on (src/CMakeLists.txt:199-205); the Qt-free core build (CI's core presets) has no such target, so `$<TARGET_FILE:midigenesis_visualhost>` in an unconditional registration breaks that configure | Pass VISUALHOST only `if(TARGET midigenesis_visualhost)`; the driver skips step 5 with a printed note when VISUALHOST is empty (the full build of record always has it) |
| I1 | Inconsistency | LOW | spec.md SC-001 "6 of 6" | In a core-only build 5 runs happen | Note in plan: 6 in the full build, 5 in a core-only build |
| C1 | Coverage | LOW | tasks.md T005 | "the MCP/visualhost suites touched" is vague | Name them: `^(mcp\.|visualhost\.)` with QT_QPA_PLATFORM=offscreen |

**Coverage**: FR-001 T003/T004; FR-002 T002/T003/T004; FR-003 T001/T002; FR-004 T002 (step 3 byte compare); FR-005 no task needed (unchanged, verified by diff); FR-006 T002; FR-007 no task (no core change); SC-001..003 T002/T005. 100%.
**Constitution**: no issues (MSVC-only CMake, core untouched). **Unmapped tasks**: none.
**Metrics**: 7 FRs, 3 SCs, 5 tasks, 100% coverage, 0 critical, 1 medium, 2 low.
**Next actions**: apply U1, I1, C1 to plan.md and tasks.md, then implement.
