# Specification Analysis Report: MG-1023

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (after `/speckit-tasks`, before implement), 2026-12-09.
Constitution 2.3.0 checked. Dispositions were applied in the same commit as this report.

## Findings

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec.md SC-002; data-model "Subset tables checked" | SC-002 counted 7 tables, but with the canonical table now in core the studio run-time rows are a table of their own: 8 tables (core canonical, studio exitTable, legacy, workspace, workspace CLI constants, evidence, parameter parser, MGL) plus the separate repo_check table | Fixed: SC-002 lists the 8 tables |
| C1 | Coverage | LOW | spec.md FR-013; tasks.md | FR-013 (copied error structs not migrated) had no task | Fixed: T022 also checks that no `{code,message}` struct definition changed |
| C2 | Coverage | LOW | tasks.md T001, T020-T022 | Process tasks name no single file | Accepted: they are run/check steps; their commands and paths are named in the text |
| D1 | Dependency | LOW | plan.md; allocation-draft §3 S7 | `tests/core/CMakeLists.txt` is under tests/** (S7 is layout moves, first writer MG-1014); this feature only appends a registration block | Fixed: plan Structure Decision notes the append-only edit and that a later S7 move carries it |
| U1 | Underspecification | LOW | tasks.md T018 | The caller list depends on the MG-1006 caller map, which is not done | Accepted: T018 already says the list is confirmed against the map at implement time; non-identical copies are left and noted |

No CRITICAL or HIGH findings. No constitution conflicts (I native C++20, II Qt-free/no I/O headers, V tests before
headers per story, VII no secrets in messages).

## Coverage summary

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 registry | yes | T004, T005 | |
| FR-002 code format | yes | T004 | |
| FR-003 no-throw helpers | yes | T004, T005 | |
| FR-004 convention text | yes | T005 | |
| FR-005 canonical table | yes | T007-T012 | |
| FR-006 agreement check | yes | T006, T009-T012 | compile-time and run-time |
| FR-007 repo_check table | yes | T006, T012 | |
| FR-008 boundary mappings | yes | T013-T015 | |
| FR-009 string helpers | yes | T016, T017 | |
| FR-010 caller moves | yes | T018, T019 | |
| FR-011 no behaviour change | yes | T021 | |
| FR-012 Qt-free | yes | T022 | |
| FR-013 structs untouched | yes | T022 | after C1 |
| SC-001..SC-005 | yes | T004, T006, T013, T016, T021 | |

Unmapped tasks: none (T001-T003 setup, T020-T022 polish).

## Metrics

- Total requirements: 13 FR + 5 SC
- Total tasks: 22
- Coverage: 100% (18/18)
- Ambiguity count: 0
- Duplication count: 0
- Critical issues: 0

## Next actions

Proceed to `/speckit-implement` once the lead reports MG-1006 done.
