# Tasks: No source file claims a measured benefit of tool use (MG-3126)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was done before this list (MG-2220, 52ed76c208). Boxes are open
for the independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A false claim cannot come back (P1)

- [x] T001 [US1] The corrected comment in `src/orchestration/roles/role_tools.cpp`; no hit in `src/` and `include/`. Test `backlog.cap_0579.ac01`.
- [x] T002 [US1] The check with its planted sentence in `tests/governance/claims/no_benefit_claim.cmake`. Test `backlog.cap_0579.ac01_planted`.

## Dependencies

None.
