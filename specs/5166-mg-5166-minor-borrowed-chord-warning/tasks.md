# Tasks: Warning for bIII, bVI and bVII in minor keys

**Input**: plan.md, spec.md, research.md

## Phase 1: User Story 1 - The wrong chord is named before it is heard

- [x] T001 [US1] Write `tests/core_standalone/mg5166_lowered_numeral_check.cpp`, register `mgl.harm.flat_on_lowered` in `tests/mgl/CMakeLists.txt`; add part 10 to `tests/cli/preview_fit.cmake`
- [x] T002 [US1] Add `loweredTwice` to `include/midigenesis/theory/theory.h` and `src/theory/harmony.cpp`
- [x] T003 [US1] Warn in `checkHarmony`, `src/mgl/harmony.cpp`; row in `src/mgl/diagnostic_registry.cpp`; sentence in `docs/mgl/grammar.md`
- [x] T004 [US1] Print the note for `--chords` in `src/cli/main.cpp`
- [x] T005 [US1] Build; `mgl.harm.flat_on_lowered`, `cli.preview_fit`, `test_mgl_harmony` and `test_theory` pass
- [x] T006 Renew the generated lists (`resources/mgl/diagnostics.json`, the quality page) at the end of the group

**Order**: as listed.

Ticked from the reader's report closeout/reads-g45-b.md (sha256 0c15fccb3a), which names the logs of candidate 45.
