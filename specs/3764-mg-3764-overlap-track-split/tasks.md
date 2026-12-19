# Tasks: _overlap tracks no longer split lanes on export (MG-3764)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: requested by the spec (AC-1, AC-2, SC-003).

## Phase 1: Setup

- [ ] T001 Record the pre-change `mgl decompile` output (plan text and stderr) of a no-overlap song and of generated funk seed 7, for the FR-004/SC-003 comparison, in the scratchpad (not committed)

## Phase 2: Foundational

- [ ] T002 Add `DecompileOptions{bool overlapLanes = true;}` and overloads `decompile(c, opts)`, `decompile(c, plan, opts)`, `decompileMidi(bytes, opts)` in include/midigenesis/mgl/decompiler.h; existing signatures forward with defaults (FR-005)

## Phase 3: User Story 1 - One track per lane (P1)

**Independent test**: planted C4 0..960 + C4 480..1440 gives one track, 480 and 960 ticks, overlap_trimmed 1.

- [ ] T003 [US1] Implement the per-track trim pass in src/mgl/decompiler.cpp: order notes by (start, pitch, original index); "duration = min(duration, next same-pitch start - start) when that start is later; left out when the next same-pitch note starts on the same tick"; count both
- [ ] T004 [US1] Emit `mgl.decompile.overlap_trimmed` and `mgl.decompile.overlap_merged` warnings with the contract wording and hint, first note's score path, in src/mgl/decompiler.cpp (add both kinds to the kinds table)
- [ ] T005 [US1] Add the planted two-note and same-start cases plus "default library call still splits" to tests/core_standalone/mgl_r6_decompile_overlap_check.cpp

## Phase 4: User Story 2 - Opt-in split, named (P2)

- [ ] T006 [US2] Add `--overlap-lanes` to the decompile option set and usage line in src/cli/mgl_cli.cpp; default passes overlapLanes=false (FR-001, FR-006)
- [ ] T007 [US2] Write tests/cli/mgl_decompile_overlap.cmake (funk seed 7 project: default has no `_overlap` track and an overlap_trimmed warning; `--overlap-lanes` has `_overlap` tracks named in the mgl.decompile.overlap note; no-overlap song byte-identical with and without the flag) and register `cli.mgl_decompile_overlap` in tests/mgl/CMakeLists.txt

## Phase 5: Polish

- [ ] T008 Build midigenesis and mg_core_tests; run cli.mgl_decompile_overlap, mgl.r6_decompile_overlap_lossless, mgl.decompile and `^cli\.mgl` (SC-004)

## Dependencies

T001 → T002 → T003/T004 → T005; T006 → T007; T008 last. US2 needs T002..T004.

## Implementation strategy

MVP is US1 through the library; US2 wires the CLI default and opt-in.
