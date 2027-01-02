# Tasks: The usage of `mgl compile` explains every option it takes

**Input**: plan.md, spec.md, research.md

## Phase 1: User Story 2 - A new option can't be forgotten (written first, it proves story 1)

- [x] T001 [US2] Write `tests/cli/mgl_compile_options.cmake` with the three tried cases and register `cli.mgl_compile_options` in `tests/cli/CMakeLists.txt`; its run before the texts are complete names the options without words

## Phase 2: User Story 1 - A person reads what an option does

- [x] T002 [US1] Add the explaining lines to `writeMglUsage` in `src/cli/mgl_cli.cpp`
- [x] T003 [US1] Add the same lines to the code block of `docs/mgl/README.md`
- [x] T004 [US1] Build `midigenesis`; `cli.mgl_compile_options` and `cli.exit_codes` pass

**Order**: T001, then T002 and T003, then T004. Nothing runs in parallel.
