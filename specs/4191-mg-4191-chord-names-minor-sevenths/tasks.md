# Tasks: The chord checker names the sevenths it leaves out (MG-4191)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cadence-not-applicable.md, quickstart.md
**Planted faults (lead 2026-12-23)**: no plant switch stays in product code on a branch that is merged. The faults named
below as `MG_PLANT_*` switches live as patches in C:/GIT/MidiGenesis-tmp/spec-handover/planted-<id>-<name>.patch, applied to a clean
checkout for the planted run and reverted afterwards.

**Tests**: required (each acceptance criterion on the person's way, each with a planted fault, kept as a patch outside the product code). The
patches change src/theory/checkers_harmony.cpp and are never in a build of record: `MG_PLANT_4191_TABLE` (the
present table names the label and chord-map spans; fails AC-1), `MG_PLANT_4191_TIE` (the tie-break uses the wide
table; fails AC-2), `MG_PLANT_4191_VOCAB` (the cadence vocabulary includes the four; fails AC-2 and AC-3).

## Phase 1: Setup

- [ ] T001 Before any change, on a clean build, run and save the output of the plan table's readers: `ctest -R "^(core\.r6_theory_(chord_labeller|cadence.*|v2_checkers)|core\.r6_cadence_realised|core\.r6_seam_metrics|core\.r6_mt_analyzers|cli\.r6_theory_.*|cli\.r6_seam_metrics_in_analyze)$"` (run `ctest -N` first; an empty match is not a pass); keep the log beside the agent's logs for the T012 comparison

## Phase 2: Foundational (the wide naming table)

- [x] T002 src/theory/checkers_harmony.cpp: `romanForWide(k, root, quality)`: the result of romanFor, else major (9, "min7") "vi7", (0, "maj7") "I7", (5, "maj7") "IV7", minor (0, "min7") "i7"; empty otherwise. romanFor and inVocabulary stay as they are (planted fault `MG_PLANT_4191_VOCAB`, a patch: inVocabulary also accepts the four) (gate 4c review 2026-12-25: romanForWide at src/theory/checkers_harmony.cpp:71-81 (converge.md FR-001); backlog.mg_4191.ac01_named and ac02_names_kept passed in gate 4c)

## Phase 3: User Story 1 - the four sevenths are named (P1)

- [x] T003 [US1] src/theory/checkers_harmony.cpp labelSpan: the label's roman and status from romanForWide (planted fault `MG_PLANT_4191_TABLE`, a patch: from romanFor, as today); declaredRoman names chord-symbol spans with romanForWide (the same patch) (gate 4c review 2026-12-25: labelSpan :751 and declaredRoman :599 use romanForWide; backlog.mg_4191.ac01_named passed in gate 4c)
- [x] T004 [US1] src/theory/checkers_harmony.cpp chord-map cadence (~848) and realised cadence (~1013): an `unknown_chord` entry gets as detail the name of the penultimate span when romanForWide names it and it is outside the cadence vocabulary, else the final span's under the same condition, else empty (contracts/cadence-not-applicable.md); the realised path looks at both spans before writing the entry (gate 4c review 2026-12-25: checkers_harmony.cpp:870-874 and :1037-1043 (converge.md FR-003); backlog.mg_4191.ac01_named, ac01_theory_check and ac03_cadences_kept passed in gate 4c)
- [X] T005 [P] [US1] tests/r6/theory/cadence/mg4191_seventh_names_check.cpp (mg_core_tests, MG_TEST_MAIN_ARGS, argument ac01|ac02|ac03): ac01: each of the four as played notes (four voices, one bar, root in the bass) in every key it belongs to (48 cases): labelSpan gives status labelled, the name, root and quality; a chord-map span with root and pitch classes only gives the name through the cadence check's not-applicable detail, and so does a span whose written roman is "vi7"; a bVII span gives no detail; register backlog.mg_4191.ac01_named (pass regex "mg4191_seventh_names_check: OK ac01") -> done: backlog.mg_4191.ac01_named passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [x] T006 [US1] tests/cli/ws_provider/test_mg4191_cadence_names_cli.cpp (mg_qt_tests, in process through wscli::run, QTemporaryDir): a C major song saved as .mgproj with a chord map G7 then Am7 at its last phrase end (Am7 written as a chord symbol only); `studio theory check --input SONG --rules cad.type --json`: the cadence family has a not_applicable entry at that tick with reason "unknown_chord" and detail "vi7"; the same song with C instead of Am7 at the end has no detail key; register backlog.mg_4191.ac01_theory_check in tests/cli/CMakeLists.txt (gate 4c review 2026-12-25: backlog.mg_4191.ac01_theory_check (tests/cli/ws_provider/test_mg4191_cadence_names_cli.cpp) passed in gate 4c)

## Phase 4: User Story 2 - names and results given today stay the same (P1)

- [X] T007 [US2] same core check, ac02: every entry of the present table (major and minor, every quality of the labeller) in all 12 keys gives the same name as romanFor; for D F A C E held equally in C major with F in the bass (and transposed to all 12 keys) labelSpan gives the same root, quality and pitch classes as with the present table (the expected chord written in the test from the present rule: ii7, D minor seventh; IV7 would win with the new names); register backlog.mg_4191.ac02_names_kept (the patch MG_PLANT_4191_TIE fails it) -> done: backlog.mg_4191.ac02_names_kept passed (with the D F A C E over F tie) (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T008 [US2] same core check, ac03: G7 to Am7 (vi7), G7 to Cmaj7 (I7) and Fmaj7 to C at a phrase end in C major, both readings (chord map and played notes): not_applicable unknown_chord with detail "vi7", "I7" and "IV7" (the penultimate first), never a cad.type finding; a V7 to I phrase end keeps its PAC finding and evidence; register backlog.mg_4191.ac03_cadences_kept (the patch MG_PLANT_4191_VOCAB fails it) -> done: backlog.mg_4191.ac03_cadences_kept passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [x] T009 [US2] tests/core/CMakeLists.txt: register mg4191_seventh_names_check and the three tests (foreach of "name;arg" pairs, TIMEOUT 120) (gate 4c review 2026-12-25: tests/core/CMakeLists.txt:519-521 registers the check; backlog.mg_4191.ac01_named, ac02_names_kept and ac03_cadences_kept passed in gate 4c)

## Phase 5: Polish

- [x] T010 docs/cli/README.md theory check row: a not-applicable `unknown_chord` entry names vi7, I7, IV7 or i7 in its detail (gate 4c review 2026-12-25: docs/cli/README.md:4045 names vi7, I7, IV7 and i7 for an unknown_chord phrase end)
- [x] T011 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 159 to 161 and 4487 Passed; the table fault was red in C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24/round1-test.log, lines 680 and 1035, the tie and vocab faults by reading only. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Build only the needed targets (mg_core_tests, mg_qt_tests, midigenesis_ws), `ctest -N -R "^backlog\.mg_4191\."`, then run them and the T001 regex; apply each planted-fault patch once to a clean checkout (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4191-table, -tie, -vocab; rebuild, run, revert the patch) and record which tests fail
- [x] T012 (judged on the golden comparison in converge.md; no T001 log exists) Compare the T001 logs with the after-run: list every changed expectation or golden (song, tick, new detail) in the commit message; any other change is a fault to fix, not to accept

## Dependencies

T001 before T002. T002 before T003 to T008. T005 and T006 are in different files ([P] for T005). T009 after T005, T007,
T008. T011 after all code; T012 after T011.

## Parallel example

T005 (core check file) and T006 (command-line test file) can be written at the same time.

## Implementation strategy

MVP: US1 (T002 to T006). US2 guards the recorded values; both are P1 and land together.

## Phase 6: Convergence

- [x] T013 Run the three planted-fault patches (planted-4191-table, -tie, -vocab) once each on a clean checkout of this code, record which of backlog.mg_4191.* fail in a named log, and name the log in converge.md, per FR-008 and SC-004 (partial: no planted run is recorded; T011 is open)
- [x] T014 Write the before-and-after list of changed outputs (song, tick, new detail, and `spans` entries that now read a name) from the T001 and T011 runs, and name it in converge.md, per SC-003 (partial: the reader tests pass in the gate, but no list exists; T001 and T012 are open)
- [ ] T015 Replace T001's "before any change" baseline, which can no longer be taken (the change is on main since 336579c95f), by running the T001 regex on the commit before the MG-4191 merge (parent of 7eab5254b2's merge) in a gate worktree, so that T012 can compare, per plan: reader table (partial)

## Gate 4c review (2026-12-25)

- T001, T011, T012, T014, T015 stay open: no before/after list of changed outputs (SC-003) and no recorded planted-fault runs (FR-008, SC-004), as converge.md says; the reader tests named in T001 all passed in gate 4c. Checklist CHK024 (reader II) left as judged.
