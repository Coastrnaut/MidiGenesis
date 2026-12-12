# Specification Analysis Report: MG-1008

Run 2026-12-09 over spec.md, plan.md, tasks.md (with research.md, data-model.md, contract) and the constitution.
Read-only pass; findings feed implement.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Inconsistency | MEDIUM | spec FR-002, fixture project | The fixture project only defines `windows-msvc` and `windows-msvc-core` presets; the new preset names can only be proven by the allow-list and own-tree refusal, not by configuring them. | Fixture driver: refusal of `build/windows-msvc-ninja` as an own tree and of an unknown preset; configure scenarios keep `windows-msvc`. |
| A2 | Coverage | MEDIUM | SC-002, T012 | The Round 6 runner test must stay green; it compares report fields exactly. | T012 runs `governance.r6_perf_runner_cmake`; no report field added (research R1). |
| A3 | Underspecification | LOW | FR-007 | Probe of a held lock needs a second process in the test. | Driver holds `gate.lock` itself around one child runner call (research R6). |
| A4 | Coverage | LOW | Edge Cases | "edit with an EDIT_FILE that does not exist" refused before any step. | Include in T001 refusal scenarios. |
| A5 | Constitution | LOW | FR-011 | Paid-window rule is process, not code. | Header comment and manifest `note` say samples are taken after the window in a quiet window (T011). |
| A6 | Inconsistency | LOW | build-input rule | CMakePresets.json and cmake/ scripts are build inputs after the MG-769 freeze; on round8 branches `governance.r6_evidence_build_record` reports build_input_after_freeze for every build-input change (already seen for MG-1006). | Expected on round8/*, reported in the group report; no change here. |

**Coverage Summary Table**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T006, T011, T012 |
| FR-002 | yes | T004 |
| FR-003 | yes | T006 |
| FR-004 | yes | T005 |
| FR-005 | yes | T008 |
| FR-006 | yes | T010 |
| FR-007 | yes | T003, T006 |
| FR-008 | yes | T009 |
| FR-009 | yes | T007 |
| FR-010 | yes | T001, T002, T012 |
| FR-011 | yes | T011 |
| SC-001..004 | yes | T001, T012 |

**Constitution Alignment Issues**: none (portable CMake, offline, honest stale/comparable marking, host name hashed).

**Unmapped Tasks**: none.

**Metrics**: 11 FR + 4 SC; 12 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0; high 0.

**Next Actions**: proceed to implement with A1, A3, A4 in the fixture driver.
