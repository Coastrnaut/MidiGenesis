# Tasks: A register is checked before the song is compiled, and a plan is written from a checked song spec

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/song-spec.md](contracts/song-spec.md)

## Phase 1: User Story 1 (P1), know before compiling

**Goal**: a refusal says what the engine needs. **Independent test**: `backlog.r8_332.ac04_register_refused_before_compile`.

- [x] T001 [US1] Advice of `mgl.compile.engine_failed` with the measured limits beside the section's bars and the register's width in `src/mgl/compiler.cpp` (FR-001, FR-002)
- [x] T002 [US1] Case `ac04` in `tests/core_standalone/song_spec_check.cpp`: refused by validation with track, section, engine, width and needed width; accepted at that width; compile replaces with another code and severity; registered in `tests/mgl/CMakeLists.txt` (SC-001)

## Phase 2: User Story 2 (P1), spec first, then the plan

**Goal**: checked spec, prompt with rules and limits, checked plan. **Independent test**: `backlog.r8_332.ac05`.

- [x] T003 [US2] Prompts `song.spec.system/user/repair` and `plan.from_spec.system/user/repair` version 1 in `src/orchestration/prompt_kit.cpp`; their hashes pinned in `tests/core_standalone/prompt_kit_check.cpp`, no other pin changed (FR-003, FR-004, SC-005)
- [x] T004 [US2] `include/midigenesis/orchestration/song_spec.h` and `src/orchestration/song_spec.cpp`: read `mg.song_spec/1` with the field rules of data-model.md, check it, limits of its engines, the two prompts, check of a plan against its spec with one finding rule for each plan rule (FR-005, FR-006, FR-007)
- [x] T005 [US2] Case `ac05` with planted files in `tests/fixtures/mgl/spec/`: good spec and plan without finding, one wrong spec for each spec rule, one wrong plan for each of the 7 plan rules, limits only of the spec's engines; planted: the state after MG-636 (no limits) does not find the narrow register (SC-002, SC-003, SC-004)
- [x] T006 [US2] `midigenesis mgl spec` in `src/cli/mgl_cli.cpp`; tests `cli.mgl_spec_*` in `tests/mgl/CMakeLists.txt` (FR-008)

## Phase 3: Proof

- [x] T007 Documentation in `docs/mgl/README.md`; interface index, honesty list, dropped-test list
- [x] T008 Build; run the new tests, the prompt, lint, engine, CLI and MCP tests; record results here

## Dependencies

T001 before T002. T003 before T004. T004 before T005 and T006. T007 and T008 last. Phase 1 and Phase 2 are independent.

## Implementation strategy

User Story 1 is the smallest useful part and stands alone. FR-009 needs no task: the studio's request is not touched, and the pins of T003 prove it.

Results 2026-12-21 on the merged branch: backlog.r8_332.ac04_register_refused_before_compile, backlog.r8_332.ac05, cli.mgl_spec_*, core.prompt_kit (six new pins, no earlier pin changed), core.prompt_voicing_text (frozen hash unchanged), ai.prompt_kit_* passed; interface index 0 defects.
