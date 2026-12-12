# Specification Analysis Report: MG-1069 Recipe lifecycle and promotion

Artifacts: spec.md (4 stories, FR-001..FR-018, SC-001..SC-006), plan.md, research.md, data-model.md, contracts/ (3),
quickstart.md, tasks.md (T001..T020), constitution. Read-only pass, 2026-12-10.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec SC-001; tasks T010 | SC-001 asks for a promotion of each of the five built-in recipes; T010 promotes only pop. | Implement T010 as a loop over the five recipe ids (three seeds each), keeping the refusal modes on pop. |
| U1 | Underspecification | LOW | spec FR-012; data-model caller map | "a project's `recipe` metadata `id@version`" assumes a saved project keeps the composition metadata written by MG-1068 (`metadata["recipe"]`); not stated where in `.mgproj` it lives. | Implement against the project JSON's metadata object and use a fixture project written by the product; note the location in the contract during implement. |
| I1 | Inconsistency | LOW | plan Source Code; ledger scope "Files: recipes.* lifecycle" | The kit command lives under tools/evidence/kit (shared S9) plus one registration line in kit_commands.cpp; the scope line names only recipes files. | Keep the kit touch to the new folder and one registration line; mention it in the merge report (shared-file note). |
| A1 | Ambiguity | LOW | spec SC-006 | "on the record machine": agent slots only measure on the dev machine. | Record the measured times in the test output and the report; the record-machine figure is the gate's. |
| C2 | Coverage | LOW | tasks T020 | `recipes status` changes the `recipes` usage text; generated command catalogs may pin it. | T020 regenerates only through cmake/goldens_update.cmake; research-owned guides under docs/lab/reference stay untouched. |

**Coverage summary**

| Requirement | Has task? | Task IDs | Notes |
|-------------|-----------|----------|-------|
| FR-001 | yes | T002, T003 | |
| FR-002 | yes | T003, T007 | |
| FR-003 | yes | T004, T006 | |
| FR-004 | yes | T006, T009, T010 | |
| FR-005 | yes | T008, T010 | |
| FR-006 | yes | T012 | |
| FR-007 | yes | T012 | |
| FR-008 | yes | T006, T008 | |
| FR-009 | yes | T013, T015 | |
| FR-010 | yes | T016, T017 | |
| FR-011 | yes | T016, T017 | |
| FR-012 | yes | T014, T015 | |
| FR-013 | yes | T006, T015 | |
| FR-014 | yes | T006, T008 | |
| FR-015 | yes | T009, T011 | |
| FR-016 | yes | T019 | |
| FR-017 | yes | T008, T009, T010 | |
| FR-018 | yes | T006 | |
| SC-001 | partial | T010 | C1 |
| SC-002 | yes | T010, T012, T015, T017 | |
| SC-003 | yes | T015 | |
| SC-004 | yes | T017 | |
| SC-005 | yes | T019 | |
| SC-006 | yes | T019 | A1 |

**Constitution alignment**: no conflicts. Qt-free library (mg_core), no network or provider, honest grade labels, no
score, independent oracle cross-check (T018), test-first planted defects.

**Unmapped tasks**: none (T001 is the MG-1044 merge prerequisite; T018-T020 are polish).

**Metrics**: 24 requirements (18 FR + 6 SC); 20 tasks; coverage 100% (SC-001 partial, C1); ambiguity 1; duplication 0;
critical 0.

**Next actions**: no CRITICAL or HIGH findings. Implementation may start after T001 (merge MG-1044, per the lead's
word of 2026-12-10 once MG-1068 is converged); apply C1 and U1 in implement.
