# Tasks: MG-166 MGL robustness

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/robustness.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create tests/unit/test_mgl_robustness.cpp (FR-001)

## Phase 2: Foundational

- [X] T002 Declare `FuzzOptions` (maxInputBytes 64 KiB, caseSeconds, maxNotes 20000, maxDiagnosticBytes 1024), `FuzzFinding`, `FuzzReport`, `mutateInput`, `checkInput`, `fuzzInputs`, `fuzzSmf`, `AdversarialCase`, `adversarialCases` ("≥ 25"), `isSanitized` in include/midigenesis/mgl/robustness.h and `sanitizeText(s, maxBytes = 1024)` in include/midigenesis/mgl/diagnostic.h (FR-001, FR-004)
- [X] T003 Write failing tests: mutation determinism; adversarial library bounded and typed; text/JSON campaign (seed 20261130, 600 mutants over sorted fixture seeds); SMF campaign (seed 4242, 400 mutants of compiled corpus exercises); sanitization of hostile JSON keys and control characters and of `sanitizeText`; corpus SMF round trip, in tests/unit/test_mgl_robustness.cpp; CTest cli.mgl_fuzz_* in tests/CMakeLists.txt; MG-166 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-166/red-phase-build.log (FR-002..FR-007)

## Phase 3: User Story 1 - Bounded failure (P1)

- [X] T004 [US1] Implement the harness and adversarial library in src/mgl/robustness.cpp (FR-001, FR-002)
- [X] T005 [US1] Run the campaigns and adversarial cases; fix every finding in the core sources concerned (typed diagnostics or bounds; no change to valid plans) and keep each reproducer in the adversarial library (FR-003, FR-005, FR-006)

## Phase 4: User Story 2 - Sanitized diagnostics (P1)

- [X] T006 [US2] Implement `sanitizeText` and apply it in `DiagnosticSink::report` and `formatDiagnostic` in src/mgl/diagnostic.cpp; sanitize diagnostics created outside the sink where the harness finds them (FR-004)

## Phase 5: User Story 3 - MIDI behaviour preserved (P1)

- [X] T007 [US3] Confirm the SMF campaign, the corpus round trip, the MG-157 compile oracle and the MG-165 pins pass unchanged; fix importer findings in core if any (FR-006)

## Phase 6: Polish

- [X] T008 Add `mgl fuzz [--seed N] [--iterations N] PLAN...` to src/cli/mgl_cli.cpp (exit 0 / 2 / 3 / 5) (FR-007)
- [X] T009 [P] Append §9.15 (robustness harness, sanitization, fixes found) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-166/ (SC-003)

## Dependencies

T002 → T003 (red) → T004 → T006 → T005 (fixes after sanitization so findings are not double counted) → T007 → T008-T009 → T010.

## Parallel Examples

T009 alongside implementation; T008 (CLI) independent of core fixes once T004 exists.

## Implementation Strategy

MVP = US1 + US2 (bounded and sanitized); US3 proves no MIDI regression.

## Phase 7: Convergence

- [X] T011 Add empty, comment-only and over-limit (1 MiB + 1 byte) inputs to the adversarial library in src/mgl/robustness.cpp per Spec Edge Cases (partial)
