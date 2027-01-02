# Tasks: The VOICING line of the MGL grammar is right

**Input**: plan.md, spec.md, research.md

## Phase 1: User Story 1 - The page says what VOICING does

- [x] T001 [US1] Write the case `voicing_page` in `tests/core_standalone/mgl_heard_words_check.cpp` and register `mgl.grammar.voicing_page` in `tests/mgl/CMakeLists.txt`
- [x] T002 [US1] Put the new sentence into both VOICING texts of `docs/mgl/grammar.md`
- [x] T003 [US1] Build `mg_core_tests`; `mgl.grammar.voicing_page` and the other VOICING tests of `mgl_heard_words_check` pass

**Order**: as listed. Nothing runs in parallel.
