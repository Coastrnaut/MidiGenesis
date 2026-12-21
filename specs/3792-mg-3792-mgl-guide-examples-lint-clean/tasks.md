# Tasks: Every MGL guide example lints clean (MG-3792)

**Input**: `specs/3792-mg-3792-mgl-guide-examples-lint-clean/` (spec.md, plan.md, contracts/guide-examples-lint.md)

## Phase 1: Setup

- [x] T001 Build mg_core_tests in the slot (build/windows-msvc-ninja/Release)

## Phase 2: Foundational

- [x] T002 Restore tests/mgl/guide_examples_lint_check.cpp (commit 76b36bb781): read README.md, docs/ without docs/lab and examples/morning_canon.mgl from the repo root argument, extract complete plan blocks, run the plan check and the lint on each, print `<doc>#<n>: findings=F skipped=S` and every finding; a parse failure fails the check; require >= 10 examples
- [x] T003 Register `core.mgl_guide_examples_lint` (mg_core only, argument PROJECT_SOURCE_DIR, TIMEOUT 300) in tests/mgl/CMakeLists.txt

## Phase 3: User Story 1 - Guide examples teach lint-clean plans (P1)

**Independent test**: `core.mgl_guide_examples_lint` reports findings=0 skipped=0 for every example.

- [x] T004 [US1] Run the check, list every example with findings or skipped rules
- [x] T005 [US1] Correct each failing example in docs/mgl/grammar.md and examples/morning_canon.mgl keeping its teaching point; keep the old song text as tests/fixtures/mgl/mg1723/morning_canon.mgl and point the MG-1723 tests at it in tests/mgl/CMakeLists.txt (FR-004, FR-008)
- [x] T006 [US1] Assert in tests/mgl/guide_examples_lint_check.cpp that every example has 0 findings and 0 skipped rules (SC-001)

## Phase 4: User Story 2 - A planted collision is reported (P1)

- [x] T007 [US2] In tests/mgl/guide_examples_lint_check.cpp, take the first clean example with a sustained harmony engine track that has a REGISTER, add a PLANTED_PAD track (ENGINE pad_voice_led, ROLE PAD, same REGISTER) and assert `lint.band.sustained_overlap` names PLANTED_PAD and the existing track (SC-002)

## Phase 5: Polish

- [x] T008 Run `^(cli\.mgl_examples_drift|core\.mgl_standalone|core\.songwriter_guide|core\.mgl_validate_engine_preconditions|core\.mgl_guide_examples_lint|backlog\.cap_0264.*|daw\.smf_roundtrip_metrics_table)$`
- [x] T009 Record the example count and the corrected examples in the hand-back
- [x] T010 [US1] Add the corrected model reference with its own pin in src/mgl/examples.cpp and include/midigenesis/mgl/examples.h, the old one byte-identical (FR-005)
- [x] T011 [US1] List the frozen reference's exact known warnings in tests/mgl/guide_examples_lint_check.cpp and compare both ways (FR-007)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 after T003; T008-T009 last.

## Implementation strategy

MVP = US1. US2 is a small addition to the same check.

## Status 2026-12-20 (slot 3)

Corrected note (the first version was wrong: it gave 32 warnings and said that the planted collision part worked).
Counted again from the output of the only run (check of commit 76b36bb781, before any example was changed):

- 21 complete examples, 6 clean and 15 not clean; 30 warnings, 0 errors, 0 skipped rules, 0 parse failures.
- Not clean: docs/mgl/grammar.md #1 #2 #4 #5 #7 #8 #9 #10 (16 warnings), the model reference #1 #2 #4 #5 #7 #8
  (9 warnings) and examples/morning_canon.mgl (5 warnings).
- By rule: `lint.register.missing` 17, `lint.directive.no_effect` 4, `lint.theme.strong_beat_chord` 4,
  `lint.theme.bar_sum` 3, `lint.theme.barline_crossing` 2.
- The planted collision part never ran: the check stops at the unclean examples before it. Whether the planted collision
  is reported was not known at that point.

The check was then taken out of the build, and the lead ruled on how to continue (spec.md, Clarifications).

Result after the decision: 14 guide examples (13 in docs, 1 song) and the 8 examples of the lint-clean reference have no finding;
the frozen reference has exactly its 10 known warnings; the planted pad in docs/mgl/grammar.md #1 is reported. The planted part
had failed at first because of the role name in the check (`PAD` for the parsed `pad`), not because of the lint.
