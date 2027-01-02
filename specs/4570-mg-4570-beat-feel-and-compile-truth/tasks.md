# Tasks: beat-feel --regions and mgl compile tell the truth

**Input**: plan.md, spec.md, research.md

## Phase 1: User Story 1 - The counts of beat-feel are true

- [x] T001 [US1] Add part 5 (counts with `--regions`, a locked section) to `tests/cli/beat_feel.cmake`
- [x] T002 [US1] Count from the stored notes in `cmdBeatFeel`, `src/cli/main.cpp`

## Phase 2: User Story 2 - A compile that writes nothing says so

- [x] T003 [US2] Write `tests/cli/mgl_compile_no_file.cmake` and register `cli.mgl_compile_no_file` in `tests/cli/CMakeLists.txt`
- [x] T004 [US2] Say it in `cmdCompile`, `src/cli/mgl_cli.cpp`, and in `docs/mgl/README.md`

## Phase 3: Proof

- [x] T005 Build `midigenesis` and `mg_core_tests`; `cli.beat_feel`, `cli.mgl_compile_no_file`, `cli.locks_before_saving_commands` and the `cli.mgl_*` tests pass

**Order**: as listed.

Ticked from the reader's report closeout/reads-g45-c.md (sha256 c6d271f240), read at 33175852db; it names the logs.
