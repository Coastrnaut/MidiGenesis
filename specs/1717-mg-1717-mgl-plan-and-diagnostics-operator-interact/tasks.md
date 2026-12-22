# Tasks: MGL operator interaction (MG-1717)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md

## Phase 1: User Story 1 - lex failure exits 4 everywhere (P1)

**Independent test**: `ctest -R "^backlog\.cap_0261\.ac01_lex_failure_exits_4$"`

- [X] T001 [US1] Write tests/cli/mgl_lex_exit_mg1717.cmake CASE ac01: a plan with "TEMPO 12é0" style non-ASCII, a valid SPEC json, a project; run the 14 PLAN-reading commands; each must exit 4 and print `mgl.lex.` on stderr; report the count
- [X] T002 [US1] Add the lex refusal helper ("Lex failure: a text PLAN whose parse diagnostics hold an error with a code starting `mgl.lex.`") to src/cli/mgl_cli.cpp and call it in cmdFixPreview, cmdSpec (--plan) and cmdFuzz (each seed, before fuzzInputs)
- [X] T003 [US1] Register backlog.cap_0261.ac01_lex_failure_exits_4 in tests/mgl/CMakeLists.txt

## Phase 2: User Story 2 - genre used or named (P2)

- [X] T004 [US2] CASE ac02 in tests/cli/mgl_lex_exit_mg1717.cmake: `generate --prompt "a techno song"` names preset techno; `--prompt "a punk song"` notice names "punk" and the default preset; register backlog.cap_0261.ac02_genre_used_or_named_fallback

## Phase 3: User Story 3 - section-local parameter (P2)

- [X] T005 [US3] Write tests/core_standalone/mgl_section_param_mg1717_check.cpp: three sections A/B/C, a contour_arch LEAD and a bass; compile with and without `IN B { PARAM rest = 0.4 }` (seed 7); "Section notes: per track, the notes whose start tick lies in [section start, section end)" identical for A and C, LEAD's B differs; planted: the PARAM at track level must make A or C differ
- [X] T006 [US3] Register backlog.cap_0261.ac03_section_parameter_local in tests/mgl/CMakeLists.txt

## Phase 4: Polish

- [X] T007 Reconfigure, build, run `^backlog\.cap_0261\.` and the MGL CLI suites (fix-preview, spec, fuzz tests); evidence/run.md; governance rows if asked

## Dependencies

T001 → T002 → T003; T004, T005-T006 independent of US1 (different files except the CMakeLists registration); T007 last.

## Implementation strategy

MVP: US1 (the only product change).
