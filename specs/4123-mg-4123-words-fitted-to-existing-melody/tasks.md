# Tasks: A person can fit marked words to a melody that is already in the song (MG-4123)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lyric-fit.md, quickstart.md
**Tests**: required by the acceptance (each AC with a test on the person's way and a planted fault)
No own build: the tests run from the combined drop (lead).

## Phase 1: Setup

- [ ] T001 Merge the fix/midi-faults tip of a7bc84cd010df279e (ec1fcd3670, after cbc36a6659) before touching src/midi/smf.cpp (agreed lines: lyric events after the track name at ~606; its controller writes at ~622-638 untouched)

## Phase 2: Foundational

- [ ] T002 [P] Add include/midigenesis/midi/lyric_marks.h and src/midi/lyric_marks.cpp: key `lyric.track.<id>`, the entry `{"words": TEXT, "events": [[tick, "syllable"], ...]}` ("words" 1..4,096 bytes, event text 1..64 bytes, ticks ascending, value at most 64 KiB), encode, decode (an entry that does not parse gives nothing), and appendLyricEvents(track, entry, RawTrack&) writing FF 05 only at ticks where the track has a note start
- [ ] T003 Call appendLyricEvents in compositionToSmf (src/midi/smf.cpp) right after each track's name meta; nothing is written for a track without an entry (FR-004, FR-005)
- [ ] T004 Add include/midigenesis/generators/lyric_fit.h and src/generators/lyric_fit.cpp: fitLyricToTrack(Composition&, StableId, text) parses the words, runs setLyricOnMelody on the part's notes, stores the entry, never touches a note, returns the fit result of data-model.md (left-out texts in typed order); refusals: unknown part, no notes, the parser's and setter's errors (FR-001, FR-002, FR-006)

## Phase 3: User Story 1 - command (P1)

- [ ] T005 [US1] Add src/cli/studio/studio_lyric.cpp with `studio lyric fit` per contracts/lyric-fit.md (report lines, JSON result, `--base-revision` or `--dry-run`, exit 5 `studio.validation.lyric`), declare addLyricCommands in src/cli/studio/studio_core.h and register it in src/cli/studio/studio_commands.cpp
- [ ] T006 [US1] Add tests/cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp (memory workspace host as in studio_edit_core_check.cpp): US1 AC1-AC4 texts, every note unchanged by id, one version, dry run writes nothing, unknown part and bad words exit 5, part without notes refused, stale base refused, a locked part gets its words with every note still locked and unchanged (analyze C1), more than 4,096 note starts refused with exit 5 and nothing stored (analyze C3); register core.mg4123.cli in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - window (P1)

- [ ] T007 [US2] Add src/gui/lyric_fit_dialog.h/.cpp (part list with the first lead part chosen, words box, Fit, Save, Close; labels and Tab order part, words, Fit, Save, Close; "This part has no melody to fit.") and the Edit menu action `actionFitLyric` "Fit words to melody..." in src/gui/mainwindow.cpp; Save applies the fit through the document as one version
- [ ] T008 [US2] Add tests/gui/test_mg4123_lyric_fit_dialog.cpp (offscreen): Fit shows the report and changes nothing, Save gives one version with the entry and all notes unchanged, empty part keeps Save disabled, every control has a visible label and Tab goes part, words, Fit, Save, Close (analyze C2); registered by the tests/gui/test_*.cpp glob of tests/qt/CMakeLists.txt (no CMake edit)

## Phase 5: User Story 3 and 4 - kept, exported, metres (P1, P2)

- [ ] T009 [US3] [US4] Add tests/core_standalone/mg4123_lyric_fit_check.cpp: the fixtures of SC-002 and SC-004 (4/4 quarter notes, 3/4 and 6/8 eighths), groups, shares, left-out names; notes unchanged; the entry survives the song's JSON save and load; export has one FF 05 per set syllable at its tick on the part's track, and without them equals the export before the fit; a stale tick is left out; register core.mg4123.fit in tests/core/CMakeLists.txt

## Phase 6: Polish

- [ ] T010 Name the records to regenerate for the lead (CLI reference and catalog for `studio lyric fit`, test audit, census) in the report; no generated file is edited by hand
- [ ] T011 Run the regex of converge.md and the studio and midi suites from the combined drop and plant the four faults of quickstart.md once each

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

- [ ] T012 Leave the lyric.track.* entries out of sameMusic so that a fit keeps an attached plan, in src/workspace/plan_bridge.cpp, with checkFittedWordsKeepAttached (attached after the fit, detached after a note edit; planted: the entries kept in the comparison), and correct docs/cli/README.md, per AC-1 (contradicts)

## Correction (lead, 2026-12-23)

- T001-T010 and T012 were ticked in 3b9f6bd742 and efc4e0f447 for work that is written but not built or run. They are
  open again: a box is ticked only from the combined drop's build and test log.
