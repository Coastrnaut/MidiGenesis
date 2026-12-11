# Analyze report: MG-1005 (run 2026-12-09, after /speckit-tasks)

Artifacts: spec.md (5 stories, FR-001..FR-017, SC-001..SC-005), plan.md, research.md, data-model.md,
contracts/test-census-cli.md, quickstart.md, tasks.md (T001..T019). Constitution 2.3.0 principles I-VII.

| ID | Category | Severity | Location | Finding | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Inconsistency | MEDIUM | contracts/test-census-cli.md | Self-test success line written as `OK <n> cases`; tools/repo_check/main.cpp:45 prints `<label> self-test: OK (<n> cases)` | Fixed: contract uses the real format |
| A2 | Underspecification | MEDIUM | tasks.md T013, FR-012 | "Inaccessible directory recorded" had no way to be planted portably (changing ACLs on the host is out of bounds) | Fixed: T013 names an injectable directory-open function for the self-test |
| A3 | Ambiguity | LOW | FR-017, T005 | Placeholder order when the build root lies inside the source root was unstated | Fixed: longest prefix first (T005) |
| A4 | Coverage | LOW | contract, `governance.r6_repo_check_helpers` | The new self-test also runs inside the all-checks self-test (900 s bound shared with every check) | Fixed: contract states cases stay small and use TempTree only |
| A5 | Coverage | LOW | FR-012, T013 | Creating a directory symlink may need a privilege on Windows | Accepted: T013 records a skip note when the host cannot create a link; the junction/link refusal logic is the same code path and is also covered by the link-root case when links can be made (Linux/macOS CI) |

Coverage: FR-001 T006; FR-002 T006/T008; FR-003 T008; FR-004 T005/T006; FR-005 T002/T003/T010; FR-006 T008;
FR-007 T007; FR-008 T008/T010; FR-009 T009/T010; FR-010 T011/T012; FR-011 T011/T012; FR-012 T013/T014; FR-013
T013/T014; FR-014 T015/T016; FR-015 T005..T018; FR-016 T005/T008/T017; FR-017 T005/T008. SC-001 T017; SC-002
T005/T009/T011/T013; SC-003 T013; SC-004 T009; SC-005 T015/T016/T019. Unmapped tasks: none (T001, T004, T019 are
setup/verification).

Constitution: no conflict (I portable std::filesystem; II no process/network, deterministic; V self-tests first; VI
no invented counts, timing kind explicit, no timing samples; VII placeholders, holdout never walked).

Metrics: 17 FR, 5 SC, 19 tasks, coverage 100%, ambiguity 1 (fixed), duplication 0, critical 0, high 0.

Next: proceed to /speckit-implement.
