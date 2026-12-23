# Tasks: Mute, solo and group of a locked track stay available in a song folder

**Input**: Design documents from `specs/3938-mg-3938-mute-solo-on-locked-track/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/listening-aids.md, quickstart.md

**Tests**: asked for by the ledger (both kinds of song, delay of 500 ms, planted faults), written before the code of their story.

## Phase 1: Setup

None: MG-3931 (the shared rule) comes first.

## Phase 2: Foundational

- [X] T001 `include/midigenesis/workspace/service.h`, `src/workspace/service.cpp`: `ChangeRequest::listeningAids` (`Strict` by default) and the same for
  `restore`; honoured only for the person, in an interactive program, for the kinds of the contract
- [X] T002 `include/midigenesis/workspace/document_bridge.h`, `src/workspace/document_bridge.cpp`: `setListeningAids`, passed on by `edit`,
  `editSequence`, `undo`, `redo` and `restoreTo` only
- [X] T003 `include/midigenesis/workspace/autosave.h`, `src/workspace/autosave.cpp`: the store job carries the setting to the writer thread

## Phase 3: User Story 1 - listen past a locked track (P1)

**Goal**: mute, solo and group work on a locked track in a folder.

**Independent test**: `test_classic_lock_rule`, `test_track_mixer`, `test_track_manager_panel`.

- [X] T004 [US1] `tests/gui/test_classic_lock_rule.cpp`, `listeningAidsOfALockedTrack` for both kinds of song with a delay of 500 ms: three
  edits, three versions, reopening, three times Undo and Redo, a lock change with a mute, Restore
- [X] T005 [US1] `tests/gui/test_track_mixer.cpp` and `tests/gui/test_track_manager_panel.cpp`: the cases for locked tracks in both kinds of song,
  with "solo only this track"
- [X] T006 [US1] `src/gui/document.cpp`: the setting after opening a folder and after switching the branch; `locksAllow` reads it from the bridge

## Phase 4: User Story 2 - the music of the track stays locked (P1)

**Goal**: the exception is no way around the lock.

**Independent test**: `test_classic_lock_rule`.

- [X] T007 [US2] `tests/gui/test_classic_lock_rule.cpp`: name, instrument, channel, MIDI volume, MIDI pan, note and controller, each alone and
  together with mute, in both kinds of song: refused, the track named, nothing stored

## Phase 5: User Story 3 - nobody else may mute a locked track (P2)

**Goal**: the strict comparison for all other writers.

**Independent test**: `core.lock_rule`.

- [X] T008 [US3] `tests/core_standalone/lock_rule_check.cpp`: approval, agent, merge, compiled plan and command line (edit, undo, restore) refused
  although the request declares `Allowed`; the person's edit without the declaration refused; a bridge without the setting refused.
  An MCP tool that would mute a locked track: `tests/core_standalone/lock_rule_check.cpp` through the check that the tools call

## Phase 6: Polish

- [x] T009 Build and run the tests of quickstart.md
- [x] T010 Plant the faults of quickstart.md, note which tests fail, take them back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3938-results.md` (result: 7 of 7 tests of quickstart.md passed, planted faults caught: 3938a by groupOfALockedTrack, lockedTrack, listeningAidsOfALockedTrack and more; 3938b by lock_rule_check.cpp, approval; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3938-results.md)

## Dependencies

T001 → T002 → T003 → T006. T004, T005 → T006. T007 and T008 need T001. T009, T010 last.

## Parallel opportunities

T005 and T008 touch other files than the rest.

## Implementation strategy

Stories 1 and 2 belong together; story 3 needs no product code, only the default.
