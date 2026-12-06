# Tasks: Transposition equivariance of seven engines (MG-884)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/exemptions.md
**Tests**: `core.r6_mt_engines` (named in the spec; planted self-tests are part of the suite).

## Phase 1: Setup

- [X] T001 Add an optional `exemption` Json to `mttest::Verdict` in tests/r6/metamorphic/mt_verdicts.h, emitted by `json()` only when set (other suites' output byte-identical)

## Phase 2: User Story 2 - Each exemption is reasoned and bounded (P1)

Independent test: seven `exemption ... bound holds` lines; a planted bound violation per kind is refused.

- [X] T002 [US2] Fixed exemption table (exactly seven entries: engine, reason, kind `velocity`/`pitch_class`/`grid_range`/`voicing`, parameters per data-model.md and research R1) in tests/r6/metamorphic/engines/engines_check.cpp
- [X] T003 [US2] Bound checks for the four kinds (first violation names engine, k, note index and note) in tests/r6/metamorphic/engines/engines_check.cpp; run on every applied shifted case of an exempt engine; errors and inapplicable cases are never covered
- [X] T004 [US2] Planted bound violations (one synthetic case per kind) refused, in tests/r6/metamorphic/engines/engines_check.cpp

## Phase 3: User Story 1 - No unexplained transposition failure (P1)

Independent test: `core.r6_mt_engines` passes; planted unexplained failure and stale exemption are refused.

- [X] T005 [US1] Audit in tests/r6/metamorphic/engines/engines_check.cpp: unexplained `fails`, stale exemption, bound `fails`, table size not seven, exempted id missing from the catalog; each a `FAIL` line
- [X] T006 [US1] Planted self-tests of the audit (unexplained failure, stale exemption, missing engine) in tests/r6/metamorphic/engines/engines_check.cpp
- [X] T007 [US1] Print one line per exemption before the verdict lines (contract format) and record the exemption on the seven rows

## Phase 4: Verification

- [X] T008 Build Release through the build token; run `mg_core_tests r6_mt_engines_check ... --write`; `git diff` shows only seven rows of tests/r6/metamorphic/engines/verdicts.json gaining `exemption` (stated golden change)
- [X] T009 `ctest --preset agent-ninja-release -R "^(core\.r6_mt_engines|core\.r6_mt_analyzers|core\.r6_mt_export)$"` passes; analyzer and export verdicts.json unchanged

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 (one file, sequential). MVP: T001-T007.

## Phase 5: Convergence

- [X] T010 Record an engine error in a moved run of an exempt engine as a bound violation (an exemption never covers an error) in tests/r6/metamorphic/engines/engines_check.cpp per Spec Edge Cases / FR-004 (partial)
