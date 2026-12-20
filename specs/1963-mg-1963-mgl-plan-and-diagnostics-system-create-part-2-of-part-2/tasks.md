# Tasks: MGL decompile keeps unequal chord splits in a bar (MG-1963)

**Input**: spec.md, plan.md, contracts/decompile-harmony.md, data-model.md

## Phase 1: Setup

(none: the planted songs are built in the test from a compiled plan)

## Phase 2: Foundational

- [ ] T001 In src/mgl/decompiler.cpp roundtripProjection: merge consecutive chord entries in the same bar that are adjacent (end == next start) and have the same symbol, root, sorted pitch classes and bass ("adjacent equal entries in one bar merged")

## Phase 3: User Story 1 - Unequal chords in a bar survive decompile (P1)

**Independent test**: `mgl.decompile_two_chords`

- [ ] T002 [US1] In src/mgl/decompiler.cpp harmony step: for a bar whose sorted pieces cover [bar start, bar end) contiguously but unequally, compute g = gcd of the piece offsets and the bar length, N = barLen / g; when "1 <= N <= 16, barLen % N == 0" write N symbols (each piece's symbol (end - start) / g times); keep the equal-split path unchanged and the refusal (`mgl.decompile.chord`) for gaps and N > 16
- [ ] T003 [US1] Add tests/core_standalone/mgl_decompile_two_chords_check.cpp: compile a planted 2-bar 4/4 plan, replace bar 1's chords with C (3 beats) + G (1 beat), decompile (notes mode), require the HARMONY bar text `C C C G`, parse and compile the plan back and require roundtripProjection equality; a 3/4 bar 2+1 gives `C C G`; an equal `F G` bar is unchanged; a bar with a gap is refused with `mgl.decompile.chord`; prints `mgl_decompile_two_chords_check: OK`
- [ ] T004 [US1] Register the program and CTest `mgl.decompile_two_chords` in tests/mgl/CMakeLists.txt (Qt-free, mg_core only)

## Phase 4: Polish

- [ ] T005 Add a row to the "Recorded behaviour changes" table of docs/mgl/grammar/versioning.md (decompile writes unequal splits as repeated symbols) with a version-corpus note
- [ ] T006 Build and run `mgl.decompile_two_chords`, `mgl.r6_decompile_overlap_lossless`, `mgl.decompile.plan_level_roundtrip`, `cli.mgl_decompile` tests through the token

## Dependencies

T001 before T003; T002 before T003; T004 after T003; T005-T006 last. MVP: User Story 1 (the only story).
