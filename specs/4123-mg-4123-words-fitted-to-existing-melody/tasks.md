# Tasks: A person can fit marked words to a melody that is already in the song (MG-4123)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lyric-fit.md, quickstart.md
**Tests**: required by the acceptance (each AC with a test on the person's way and a planted fault)
No own build: the tests run from the combined drop (lead).

## Phase 1: Setup

- [X] T001 Merge the fix/midi-faults tip of a7bc84cd010df279e (ec1fcd3670, after cbc36a6659) before touching src/midi/smf.cpp (agreed lines: lyric events after the track name at ~606; its controller writes at ~622-638 untouched) (done: ec1fcd3670, the fix/midi-faults tip, is an ancestor of this branch (git merge-base --is-ancestor))

## Phase 2: Foundational

- [X] T002 [P] Add include/midigenesis/midi/lyric_marks.h and src/midi/lyric_marks.cpp: key `lyric.track.<id>`, the entry `{"words": TEXT, "events": [[tick, "syllable"], ...]}` ("words" 1..4,096 bytes, event text 1..64 bytes, ticks ascending, value at most 64 KiB), encode, decode (an entry that does not parse gives nothing), and appendLyricEvents(track, entry, RawTrack&) writing FF 05 only at ticks where the track has a note start (done: core.mg4123.fit among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T003 Call appendLyricEvents in compositionToSmf (src/midi/smf.cpp) right after each track's name meta; nothing is written for a track without an entry (FR-004, FR-005) (done: core.mg4123.fit and core.midi_round_trip_examples among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T004 Add include/midigenesis/generators/lyric_fit.h and src/generators/lyric_fit.cpp: fitLyricToTrack(Composition&, StableId, text) parses the words, runs setLyricOnMelody on the part's notes, stores the entry, never touches a note, returns the fit result of data-model.md (left-out texts in typed order); refusals: unknown part, no notes, the parser's and setter's errors (FR-001, FR-002, FR-006) (done: core.mg4123.fit among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))

## Phase 3: User Story 1 - command (P1)

- [X] T005 [US1] Add src/cli/studio/studio_lyric.cpp with `studio lyric fit` per contracts/lyric-fit.md (report lines, JSON result, `--base-revision` or `--dry-run`, exit 5 `studio.validation.lyric`), declare addLyricCommands in src/cli/studio/studio_core.h and register it in src/cli/studio/studio_commands.cpp (done: core.mg4123.cli among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T006 [US1] Add tests/cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp (memory workspace host as in studio_edit_core_check.cpp): US1 AC1-AC4 texts, every note unchanged by id, one version, dry run writes nothing, unknown part and bad words exit 5, part without notes refused, stale base refused, a locked part gets its words with every note still locked and unchanged (analyze C1), more than 4,096 note starts refused with exit 5 and nothing stored (analyze C3); register core.mg4123.cli in tests/core/CMakeLists.txt (done: core.mg4123.cli among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))

## Phase 4: User Story 2 - window (P1)

- [X] T007 [US2] Add src/gui/lyric_fit_dialog.h/.cpp (part list with the first lead part chosen, words box, Fit, Save, Close; labels and Tab order part, words, Fit, Save, Close; "This part has no melody to fit.") and the Edit menu action `actionFitLyric` "Fit words to melody..." in src/gui/mainwindow.cpp; Save applies the fit through the document as one version (done: test_mg4123_lyric_fit_dialog among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T008 [US2] Add tests/gui/test_mg4123_lyric_fit_dialog.cpp (offscreen): Fit shows the report and changes nothing, Save gives one version with the entry and all notes unchanged, empty part keeps Save disabled, every control has a visible label and Tab goes part, words, Fit, Save, Close (analyze C2); registered by the tests/gui/test_*.cpp glob of tests/qt/CMakeLists.txt (no CMake edit) (done: test_mg4123_lyric_fit_dialog among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))

## Phase 5: User Story 3 and 4 - kept, exported, metres (P1, P2)

- [X] T009 [US3] [US4] Add tests/core_standalone/mg4123_lyric_fit_check.cpp: the fixtures of SC-002 and SC-004 (4/4 quarter notes, 3/4 and 6/8 eighths), groups, shares, left-out names; notes unchanged; the entry survives the song's JSON save and load; export has one FF 05 per set syllable at its tick on the part's track, and without them equals the export before the fit; a stale tick is left out; register core.mg4123.fit in tests/core/CMakeLists.txt (done: core.mg4123.fit among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))

## Phase 6: Polish

- [X] T010 Name the records to regenerate for the lead (CLI reference and catalog for `studio lyric fit`, test audit, census) in the report; no generated file is edited by hand (done: the records were named to the lead and regenerated on integ/round3-small with the tools, none by hand: 97fb867985 (tool catalog, action audit, command catalog, interface index), bb0fd60deb (panel reference), 0a8663d970 (keyboard list), ea12ed004e (CLI parity script))
- [X] T011 Run the regex of converge.md and the studio and midi suites from the combined drop and plant the four faults of quickstart.md once each (2026-12-24, slot-6 build instead of a drop: core.mg4123.fit, core.mg4123.cli, test_mg4123_lyric_fit_dialog, core.mgl_compile_guard, core.r6_studio_plan_apply passed, group-logs/g5/t2.log; the four step-2 faults, planted-4123-step2-*.patch, each turned a test red, spec-handover/MG-4123-plants-run-2026-12-24/)

## Dependencies

T001 before T003. T002 before T003 and T004. T004 before T005 and T007. Tests follow their code.

## Implementation strategy

MVP: T002-T006 (command and export). Then the window (T007-T008), then the metre and export check (T009).

## Notes from implement (2026-12-23, written, not built)

- The window test is registered by the glob of tests/qt/CMakeLists.txt (tests/gui/test_*.cpp); tests/gui has no CMakeLists.txt.
- The Edit entry is "Fit &words to melody..." (Alt+E, W; the only free letter that reads well). Catalogued in
  resources/ux/ia-catalogue.json (action:actionFitLyric, dialog:LyricFitDialog), src/shell/levels.cpp, the digest pins
  (tests/governance/r8/resources_digests.cmake, resources/MANIFEST.json), tests/cli/studio/audit/coverage-map.json and
  tests/cli/studio/parity/parity-map.json with a golden case in parity_check.cpp (seam gen::fitLyricToTrack).
- Records to regenerate from the combined drop (T010, no hand edit): the studio catalogs
  (`cmake -DCLASS=catalogs "-DREASON=MG-4123 studio lyric fit" -P cmake/goldens_update.cmake`, command-catalog.md among
  them), the action audit (tests/cli/studio/audit/studio_action_audit.cmake MODE=write), the parity report
  (`mg_core_tests r6_cli_parity_check map <root> --write`), the interface index
  (tests/governance/interface_index/interface_index.cmake MODE=write) and the generated UX inventory and IA catalogue pages.
- Lead correction 2026-12-23: a fit must not detach the plan (the composer would refuse every proposal although no note
  changed). sameMusic (src/workspace/plan_bridge.cpp) leaves the lyric.track.* entries out, as MG-3933 (7ea90e188d,
  feat/locks-central) does for region locks; test checkFittedWordsKeepAttached in
  tests/core_standalone/workspace_plan_bridge_check.cpp (core.workspace_plan_bridge_standalone). The guide is corrected.

## Phase 8: Convergence (lead correction 2026-12-23)

- [X] T012 Leave the lyric.track.* entries out of sameMusic so that a fit keeps an attached plan, in src/workspace/plan_bridge.cpp, with checkFittedWordsKeepAttached (attached after the fit, detached after a note edit; planted: the entries kept in the comparison), and correct docs/cli/README.md, per AC-1 (contradicts) (done: core.workspace_plan_bridge_standalone among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))

## Correction (lead, 2026-12-23)

- T001-T010 and T012 were ticked in 3b9f6bd742 and efc4e0f447 for work that is written but not built or run. They are
  open again: a box is ticked only from the combined drop's build and test log.

## Phase 9: User Story 5 - nothing of the words is lost without a word (P2, lead 2026-12-23)

**Goal**: a compile names the fitted words it drops, an export names the syllables it leaves out.
**Independent test**: quickstart.md step 3. Written on fix/small-ends-before-gate, not built or run: the boxes stay open
until the build's log shows the tests and the planted faults.

- [X] T013 [P] [US5] Tests first: tests/core_standalone/mgl_compile_guard_check.cpp (an attached plan with words asks, both losses in one message, texts without words unchanged), tests/cli/studio/plan/studio_plan_core_check.cpp fittedWordsGuard (exit 7 names part and words, nothing written, `--replace` warns, the version before keeps the entry), tests/gui/test_mgl_advanced_panel.cpp fittedWordsNeedSecondApply and fittedWordsWithoutWorkspaceAreNamed, tests/gui/test_workbench_workspace.cpp loadPlanNamesTheDroppedWords (FR-007, SC-005) (done: core.mgl_compile_guard, core.r6_studio_plan_apply, test_mgl_advanced_panel and test_workbench_workspace among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T014 [P] [US5] Tests first: tests/core_standalone/mg4123_lyric_fit_check.cpp exportNamesMovedSyllables (2 of 5 named with text and bar, the report lines, the report file, part number without muted parts, same bytes, no line when none is left out) and wordsOfTheSong (part name or role, cut at a character, at most four parts, removed part, unreadable entry) (FR-007, FR-008, SC-006) (done: core.mg4123.fit among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T015 [US5] Add fittedWordsText and droppedWordsText to include/midigenesis/midi/lyric_marks.h and src/midi/lyric_marks.cpp; let the compile guard ask for the words (include/midigenesis/workspace/mgl_compile_guard.h, src/workspace/mgl_compile_guard.cpp) and use it in src/gui/mgl_editor.cpp and src/cli/studio/studio_plan.cpp; the sentence after a compile in src/gui/composer_workbench.cpp, in src/gui/mgl_editor.cpp for a document without a workspace and in the `warnings` of `plan apply --replace` (FR-007) (done: core.mgl_compile_guard among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T016 [US5] Add the left-out syllables to SmfExportReport (include/midigenesis/midi/smf.h, src/midi/smf.cpp), print and count them in src/export/package.cpp, number them as written in src/export/production_midi.cpp, and add them to the notes of src/cli/studio/studio_album_export.cpp (FR-008) (done: core.mg4123.fit and core.midi_value_limits among them; the 32 tests of the converge.md regex passed in the combined build (04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; core.shell_levels, governance.r8_resources_digests and the action audit and parity checks at fd41692173, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log))
- [X] T017 [US5] Say both in docs/cli/README.md and docs/guides/professional.md (done: docs/cli/README.md:2665-2675 and docs/guides/professional.md:308; judged right by reader EE, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 16, the gap closed in docs/cli/README.md:2669-2670 (0458222976), right on second look, reader GG A11)
- [X] T018 [US5] Run quickstart.md step 3 in the build with its three planted patches, and regenerate the studio catalog for the `--replace` text of `plan apply` together with the records of T010 (2026-12-24, slot-6: planted-4123-words-dropped-silent, -load-plan-silent (rerun with mg_qt_tests) and -left-out-syllable-silent each turned a test red, spec-handover/MG-4123-plants-run-2026-12-24/; the catalogue regenerated by regen_generated at 3ddfdfc74f had no plan apply change left, group-logs/g5/lists-g5final2.log)

Dependencies: T013 and T014 before T015 and T016; T018 after the build.
