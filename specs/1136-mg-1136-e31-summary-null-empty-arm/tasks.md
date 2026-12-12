# Tasks: MG-1136 E31 summary writes null for an empty arm

**Input**: specs/1136-mg-1136-e31-summary-null-empty-arm/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: requested (FR-006).

## Phase 1: Setup

- [x] T001 Confirm the five summary sites that call the empty-to-0 mean in tools/evidence/entries/e31.cpp (research.md R1)

## Phase 2: Foundational

- [x] T002 Add the Qt-free helper tools/evidence/entries/e31_summary.h: `meanOrNull(values)` (null when empty, else `Json(xs::mean(values))`) and a `NoSource` list that records `{"field", "n": 0, "reason": "no values for this arm"}` for each null in write order

## Phase 3: User Story 1 - no false zero (P1)

**Independent test**: evidence.e31_empty_arm planted cases C1 and C3 pass.

- [x] T003 [US1] Use the helper for conformance relations_pass and duplicate_flags_per_album per arm, order_percentile B/C/A and evaluations_used A in tools/evidence/entries/e31.cpp; write `secondary.no_source` only when the list is not empty (both outcomes)
- [x] T004 [P] [US1] Planted test tests/evidence/entries/test_e31_empty_arm.cpp: C1 (all A percentiles null -> A_chosen null, one no_source entry with n 0), C3 (an arm with no ok cells -> both conformance fields null and listed), the not_estimable path shares the rule
- [x] T005 [US1] Register `evidence.e31_empty_arm` (exit code, FAIL_REGULAR_EXPRESSION "FAIL:"; no pass pattern, governance.r6_test_honesty; the program prints `e31_empty_arm: OK` on success) in tests/evidence/entries/CMakeLists.txt

## Phase 4: User Story 2 - values unchanged (P1)

**Independent test**: byte-identity checks in evidence.e31_empty_arm and the existing E31 tests pass unchanged.

- [x] T006 [US2] In tests/evidence/entries/test_e31_empty_arm.cpp add C2 ({0.2, 0.4} -> 0.3), C5 (all relations fail -> 0.0, not listed) and the byte check: canonical dumps of the helper's value equal the dumps of `Json(xs::mean(v))` for several value sets, and an empty NoSource writes no key
- [x] T007 [US2] Run the existing E31 tests (research.r6_e31, the E31 C++ port test, evidence.r7_entries_unit) and the migration equivalence test if it runs; if research.r7_equiv_e31 compares old 0 with new null, accept exactly the fields listed in `no_source` in tests/r6/e31/test_e31_entry.py (research.md R4)

## Phase 5: Polish

- [x] T008 Header comment of tools/evidence/entries/e31.cpp names the MG-1136 rule; quickstart.md commands verified
