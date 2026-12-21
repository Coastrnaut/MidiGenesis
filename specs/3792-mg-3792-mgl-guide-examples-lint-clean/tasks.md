# Tasks: Every MGL guide example lints clean (MG-3792)

**Input**: `specs/3792-mg-3792-mgl-guide-examples-lint-clean/` (spec.md, plan.md, contracts/guide-examples-lint.md)

## Phase 1: Setup

- [ ] T001 Build mg_core_tests in the slot (build/windows-msvc-ninja/Release)

## Phase 2: Foundational

- [ ] T002 Write tests/mgl/guide_examples_lint_check.cpp: read the three documents and examples/morning_canon.mgl from the repo root argument, extract complete `mgl` blocks ("```mgl" fence, text starting with "MGL 1"), lint each with mgl::lintPlan, print `<doc>#<n>: findings=F skipped=S` and every formatted finding; an example that does not parse fails the check naming `<doc>#<n>`; require >= 10 examples
- [ ] T003 Register `core.mgl_guide_examples_lint` (mg_core only, argument PROJECT_SOURCE_DIR, TIMEOUT 300) in tests/mgl/CMakeLists.txt

## Phase 3: User Story 1 - Guide examples teach lint-clean plans (P1)

**Independent test**: `core.mgl_guide_examples_lint` reports findings=0 skipped=0 for every example.

- [ ] T004 [US1] Run the check, list every example with findings or skipped rules
- [ ] T005 [US1] Correct each failing example in its source (docs/mgl/README.md, docs/mgl/grammar.md, or src/mgl/examples.cpp for the model reference) keeping its teaching point; if a reference example changed, re-pin kModelReferenceSha256 in include/midigenesis/mgl/examples.h with a pin-history note and regenerate tests/resources/generated/reference/mgl/model-reference.md with `midigenesis mgl examples --out`
- [ ] T006 [US1] Assert in tests/mgl/guide_examples_lint_check.cpp that every example has 0 findings and 0 skipped rules (SC-001)

## Phase 4: User Story 2 - A planted collision is reported (P1)

- [ ] T007 [US2] In tests/mgl/guide_examples_lint_check.cpp, take the first clean example with a sustained harmony engine track that has a REGISTER, add a PLANTED_PAD track (ENGINE pad_voice_led, ROLE PAD, same REGISTER) and assert `lint.band.sustained_overlap` names PLANTED_PAD and the existing track (SC-002)

## Phase 5: Polish

- [ ] T008 If the reference changed, run `^(cli\.mgl_examples_drift|core\.mgl_standalone|core\.songwriter_guide|core\.mgl_validate_engine_preconditions|core\.mgl_parity.*)$`; always run `^core\.mgl_guide_examples_lint$`
- [ ] T009 Record the example count, the corrected examples and whether the reference pin changed in the hand-back

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 after T003; T008-T009 last.

## Implementation strategy

MVP = US1. US2 is a small addition to the same check.

## Status 2026-12-20 (slot 3): parked, needs a lead decision

The check (T002, commit 76b36bb781, `tests/mgl/guide_examples_lint_check.cpp`) was built and run, then taken out of the
build so the branch stays green. It found 15 of 21 complete examples not lint clean (32 warnings, 0 errors, 0 skipped):
docs/mgl/grammar.md #1 #2 #4 #5 #7 #8 #9 #10, the model reference #1 #2 #4 #5 #7 #8, and examples/morning_canon.mgl
(mostly `lint.register.missing`, plus `lint.theme.bar_sum`, `lint.theme.barline_crossing`, `lint.directive.no_effect` and
`lint.theme.strong_beat_chord`). The planted collision part worked. Fixing them touches pinned records of passed features:
- examples/morning_canon.mgl: `cli.mgl_lint_summary_mg1723*` expects exactly its 5 warnings (MG-1723), and DAW and MCP
  parity tests and the MGL versions manifests read it.
- The model reference (src/mgl/examples.cpp) is embedded in every v2/v3 planner prompt: a fix needs a new
  `kModelReferenceSha256` pin and changes the bytes of every planner request (factory approvals bind exact bytes).
Options for the lead: (a) fix grammar.md and the model reference with a pin note and leave morning_canon (a deliberate
lint teaching example) out of scope; (b) make the check accept documented teaching findings per example; (c) re-scope.
T002-T009 stay open.
