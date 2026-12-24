# Tasks: The album panel plays the selected boundary range

**Input**: Design documents from `specs/3946-mg-3946-album-range-playback/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/album-range-playback.md, quickstart.md
**Tests**: requested (offscreen QtTest, ledger AC-3).

## Phase 1: Setup

- [X] T001 Declare in src/gui/album_panel.h: `void setTransport(qt::TransportService*)`, `void setAudioDeviceCheck(std::function<bool()>)`, `bool selectTrack(const QString& id)`, `bool playBoundary(int k)`, `bool checkRangeEnd()`, `QStringList boundaryRows() const`, `std::optional<analysis::BoundaryPlayRange> playedRange() const`, `double rangeLength() const`, `static QString boundaryRowText(const analysis::BoundaryEntry&)`; members `QListWidget* boundaries_`, `QTimer* rangeTimer_`, the transport, the check, the selected track id, the played range and length

## Phase 2: Foundational

- [X] T002 In src/gui/album_panel.cpp implement `boundaryRowText` per data-model.md: "<k>. <declared|proposed> boundary at bar <b>" + (declared: ": <before> to <after>") + ", novelty <value to 2 decimals>" or ", no novelty reading"; and a private song read: `AlbumService(*service).head()` -> the track's position -> `exportInputs(album)[pos].score` (FR-001, research R1)

## Phase 3: User Story 1 - Hear the bars around a section boundary (P1)

**Goal**: rows from the core report; a selected row plays the core excerpt of its range and stops at the range length.
**Independent test**: rows equal the core report; selecting a row loads the core excerpt, plays from 0 and stops at the length.

- [X] T003 [US1] In src/gui/album_panel.cpp add `albumBoundaryList` (accessible name "Section boundaries of the selected track") under the track list; `selectTrack(id)` and a change of the track list's current row fill it from `analysis::boundaryReport(song)`; the empty lines "Select an album track to list its boundaries." / "No album yet" / "Track <id> has no music yet" / "No boundaries in track <id>" (FR-001, Edge Cases)
- [X] T004 [US1] Implement `playBoundary(k)`: device check first (T006); `boundaryPlayRange(song, report, k)`; release a previous range; `claimAndLoad(CandidateAudition, "album-boundary", key, boundaryExcerpt(song, range))`; `play()`; length = end - start seconds; status "Playing boundary <k>: bars <first> to <last> of track <id>." (+ " (clamped at the song's edge)"); start the 25 ms `rangeTimer_`; a current-row change of the boundary list and Enter on it call it (FR-002, FR-004, Clarifications)
- [X] T005 [US1] Implement `checkRangeEnd()`: not the owner any more -> stop the timer, status "Stopped: another part of the studio is using the player."; position >= length, or the transport no longer playing (the excerpt ended first) -> transport stop, timer stopped, return true; and in `refresh()` (document change) rebuild the boundary list and release a loaded range (FR-003, FR-007)
- [X] T006 [US2] (in this phase because T004 calls it first) Implement the device check in src/gui/album_panel.cpp: no transport, or the check returns false -> status "Not played: no audio output device is available. Connect or turn on an audio output, then select the boundary again." and nothing claimed; a play() failure with code playback.no_device -> the same words and `release(CandidateAudition)` (FR-005)
- [X] T007 [P] [US1] In src/gui/studio_shell.cpp give the docked album panel `w_->transport()` (plan)
- [X] T008 [P] [US1] Write tests/gui/test_album_range_playback.cpp slot `rowsMatchTheCoreReport` (the test writes an original MGL plan with four sections to a temporary folder; `createAlbum` + `addTrack`; `selectTrack("one")`; rows equal `boundaryRowText` of every core report entry in order; naming defects empty) and slot `selectingARowPlaysItsRange` (`TransportService(false)`, check true: select row k -> owner CandidateAudition with label "album-boundary", `playedRange()` equals `boundaryPlayRange(song, report, k)` field by field, `rangeLength()` equals end - start seconds, the loaded duration is at least the length; seek to min(length, loaded duration), `checkRangeEnd()` true and the transport stopped) (SC-001, SC-002)

## Phase 4: User Story 2 - No audio output, no playback (P1)

**Independent test**: with the check false nothing is loaded and the refusal words are shown.

- [X] T009 [US2] Add slot `noDeviceLoadsNothing` to tests/gui/test_album_range_playback.cpp: check false -> `playBoundary(1)` false, transport owner None and load count 0, status equals the refusal words; a panel with no transport refuses the same way (SC-003)

## Phase 5: Polish

- [X] T010 Re-read FR-001..FR-007 against src/gui/album_panel.cpp; confirm tests/gui/test_album_panel.cpp needs no change (it reads only `albumTrackList`, the commands and the export) (SC-004)
- [X] T011 Combined build of MG-3940..3946 (fresh configure for the new test, build token, `-j 5`, targets per quickstart.md) and offscreen run of `test_album_range_playback` and `test_album_panel` through the test token with `--timeout 900` (2026-12-24, slot-2b at e184ec5595, fresh configure: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log)
- [X] T012 The focus alone chooses no track and no boundary row (spec, Clarifications; found by the reading of 2026-12-23): `ChosenRowList` in src/gui/album_panel.cpp; slot `focusChoosesNothing` in tests/gui/test_album_range_playback.cpp with a plain list as the planted fault, and `rowsMatchTheCoreReport` reads the "no track" line in the open window with the focus (run 2026-12-24: both slots pass, group-logs/g3/test-green-1.log; planted-3946-plain-list turns focusChoosesNothing and rowsMatchTheCoreReport red, spec-handover/3946-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 -> T002 -> T003 -> T006 -> T004 -> T005 -> T010 -> T011; T007 and the tests T008, T009 need T001 only to compile and run after T005.

## Parallel examples

T007 (studio shell) and T008 (test file) beside T003-T005 (panel).

## Implementation strategy

MVP is US1 (T001-T005, T007). Build and test are left for T011, the combined build (lead ruling).
