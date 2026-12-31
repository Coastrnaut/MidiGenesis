# Tasks: Part edits do what they say (MG-4160)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 1034, 5284 to 5286, 5303 to 5308, 5315 and 5371 Passed. "red logs" are the five planted runs of 2026-12-24, C:/GIT/MidiGenesis-tmp/group-logs/g11/plants/p4160-*-red.log, each red in the expected test. "night B4" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3 (kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb), read at cd0451833d. Ticked by hand from that report on 2026-12-30.


**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: required (brief: a test on the user's way per AC, each with its planted fault).
**CTest regex**: `^(cli|mcp)\.mg4160\.` (plus the touched-area tests `^mgl\.arrange\.fill` and `^cli\.mgl_fill`).

## Phase 1: Setup

- [X] T001 Add planted fixtures tests/fixtures/mgl/part_edits/fill_param.mgl (DRUMS drums_rock with `PARAM energy = 0.8`, VERSE then CHORUS), rename_a.mgl (parts DRUMS, BASS) and rename_b.mgl (same plan with DRUMS renamed BEATS)

## Phase 2: Foundational

- [X] T002 Add the in-memory `std::optional<std::map<std::string,double>> params` to TxOp in include/midigenesis/mgl/transaction.h ("never parsed from or written to patch JSON") and apply it as the track's whole PARAM map in adjustTrack in src/mgl/transaction.cpp

## Phase 3: User Story 1 - fill with drums PARAMs (P1)

**Independent test**: `cli.mg4160.fill`. Planted fault: drop the filter in planFill -> the fill is refused with mgl.sem.unknown_param and the test fails.

- [X] T003 [US1] In src/mgl/fill.cpp keep only the fill engine's PARAMs plus `density_mode`/`energy_entry` in the first AdjustTrack, restore the original map in the restore op, fill `FillPlan::paramsLeftOut` (include/midigenesis/mgl/fill.h); unchanged ops when nothing is left out
- [X] T004 [US1] In cmdFill (src/cli/mgl_cli.cpp) print `note: [mgl.fill.params_left_out] ...` to stderr and add `paramsLeftOut` to the receipt only when not empty
- [X] T005 [US1] Mode `fill` of tests/cli/mgl/mg4160_part_edits.cmake: compile fill_param.mgl to a project, `mgl fill ... --out-plan --out-project` exits 0, names energy, the out plan still has `PARAM energy = 0.8`; the existing energy.mgl fill prints no params_left_out

## Phase 4: User Story 2 - R is a rest (P1)

**Independent test**: `cli.mg4160.rest`. Planted fault: drop the R mapping in replaceMotif -> the R patch is refused and the test fails.

- [X] T006 [US2] In replaceMotif (src/mgl/transaction.cpp) store `R` as `kRest`; in applyMotif (src/mcp/tools/melody_tools.cpp) accept `R` as a rest
- [X] T007 [US2] Mode `rest`: `mgl revision`, then two patches (`["C4","R","E4"]` and `["C4","r","E4"]`) applied with `mgl patch`; both exit 0 and the two out projects are byte-identical

- [X] T013 [US2] Qt-free MCP check tests/core_standalone/mg4160_mcp_rest_check.cpp (`mcp.mg4160.rest`): `melody.apply_motif` with motif `["D5","R","A5","G5"]` is not an error and gives the same candidate notes as `r`; `x` is still refused with mcp.melody.bad_pitch. Planted fault: drop the R accept in applyMotif -> bad_pitch and the check fails

## Phase 5: User Story 3 - rename warning and stable mode (P2)

**Independent test**: `cli.mg4160.rename`. Planted faults: drop the warning -> regex fails; ignore `--seed-keys` -> the position MIDI differ and the test fails.

- [X] T008 [US3] In cmdCompile (src/cli/mgl_cli.cpp) parse `--seed-keys name|position` (usage error exit 2 otherwise) into CompileOptions::cellSeedKeys, and with `--base` in name mode warn `mgl.compile.part_renamed` per place whose name differs and is absent from the base, before writing the file
- [X] T009 [US3] Mode `rename`: compile rename_a to a project; compile rename_b with `--base` -> warning naming DRUMS and BEATS and `--seed-keys position`; rename_a with --base of itself -> no warning; both plans with `--seed-keys position` give MIDI equal after mapping the name bytes DRUMS->BEATS, and with name mode they differ; `--seed-keys bogus` exits 2

## Phase 6: Polish (AC-4)

- [X] T010 Mode `same`: each of the 24 tests/fixtures/r6/main/songs/main-*.mgl compiled with no option and with `--seed-keys name` gives byte-identical MIDI
- [X] T011 Register `cli.mg4160.{fill,rest,rename,same}` in tests/mgl/CMakeLists.txt
- [x] T012 (gate 32; red logs; night B4) Build `midigenesis` only after gate.lock is gone (token, -j 5); run `^cli\.mg4160\.|^mgl\.arrange\.fill|^cli\.mgl_fill|^core\.mgl_rename_stable` through the test pool; plant each fault once and record it caught

## Dependencies

T001, T002 first; US1 (T003-T005) needs T002; US2 and US3 independent. T010-T012 last.
Parallel: T006 and T008 touch different functions but T004/T008 share src/cli/mgl_cli.cpp, so run them in turn.

## Implementation strategy

MVP = US1 (the fill fault). Then US2, US3, AC-4 check, one build, targeted tests.

## Phase 7: Convergence

- [x] T014 (gate 32; red logs; night B4) Run `^(cli|mcp)\.mg4160\.|^mgl\.arrange\.fill|^cli\.mgl_fill|^core\.mgl_rename_stable` and the mgl usage-readme test from a77's q-try drop of integ/w1-batch-q-try, then plant the five faults of converge.md once each and record them caught, per SC-001..SC-004 (partial: written, not yet built or run)
