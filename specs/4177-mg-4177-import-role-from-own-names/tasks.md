# Tasks: A song exported by MidiGenesis is read back with its own track roles (MG-4177)

**Input**: specs/4177-mg-4177-import-role-from-own-names/ (spec.md, plan.md, research.md, data-model.md,
contracts/role-reading.md, quickstart.md)

**Tests**: requested (test first). No build or test run in this round: tasks marked **[round 2]** run in the lead's
shared second round.

## Phase 1: Setup

- [X] T001 Bind MG-4177 and point .specify/feature.json at the spec folder (done by `mg_ledger bind`); restore
  .specify/feature.json to main's value before the branch is handed over

## Phase 2: Foundational

- [X] T002 Write the core test first, tests/core_standalone/mg4177_import_roles_check.cpp: a song of 13 tracks, one per
  role, each named after its role ("Arpeggio", "LEAD", "pad 2", "bass_1", ... ) with a program that alone reads as another
  role, written with compositionToSmf/writeSmf and read back; channel 10 tracks named "lead" and "percussion"; a file
  with foreign names ("Synth 1", "ARP", "Lead Guitar", "pad 2024", "pad - 2", "Bäss"); a file with song marks that
  disagree with a name; bass by register with a low single-line track named "lead"; planted faults: the program-only
  reading under names_v2 and a names_v2 default must fail the judging functions
- [X] T003 Register it in tests/core/CMakeLists.txt as `core.mg4177_import_roles` (pass regex "mg4177_import_roles_check: OK")
- [X] T004 Add `enum class RoleReading { ProgramV1, NamesV2 }`, `roleReadingName()` ("program_v1", "names_v2"),
  `roleNamedByTrackName(const std::string&)` ("trim spaces (U+0020) and tabs at both ends; lower-case the letters A to Z
  (no other character is changed)"; a role name alone, or followed by exactly one of ` `, `_`, `-` and 1 to 3 digits),
  `ImportOptions.roleReading` (default ProgramV1) and `ImportReport.namedRoles` in include/midigenesis/midi/smf.h

## Phase 3: User Story 1 - My own song comes back with its roles (P1)

**Goal**: under names_v2 a note track without a mark takes the role its file track name says.
**Independent test**: T002's 13-role file gives 13 of 13; the studio window test T009.

- [X] T005 [US1] In src/midi/smf.cpp at the note-track role (`markedRole(...).value_or(inferRole(...))`): under NamesV2,
  when there is no mark and the file track name says a role, use it and push the track id to `rep.namedRoles`; else as
  today. Implement roleReadingName and roleNamedByTrackName next to inferRole
- [X] T006 [US1] Pass `OpenOptions.roleReading` (include/midigenesis/midi/song_open.h, default ProgramV1) to
  ImportOptions in src/midi/song_open.cpp; in assignBassByRegister skip tracks listed in `report.namedRoles`
- [X] T007 [US1] In src/gui/mainwindow.cpp importMidiFileCommand set `options.roleReading = midi::RoleReading::NamesV2`
  beside keepReleaseVelocity; in importMidiFile add " Roles from track names: <track> (<role>), ...." when
  `report.namedRoles` is not empty (song track names, roleName)
- [X] T008 [US1] Mark precedence: a marked track never joins namedRoles and gets no remark (src/midi/smf.cpp, same site)
- [X] T009 [US1] Write the offscreen studio window test tests/gui/test_mg4177_import_roles.cpp: export a 13-role song to a
  temporary .mid, import it through `importMidiFileCommand` with a path provider, judge the roles of
  `document()->comp()` and the status message; planted: the program-only roles fail the judge

## Phase 4: User Story 2 - Other files are read as before (P1)

- [X] T010 [US2] In T002: foreign names give byte-identical songs (canonical hash) and reports in both readings; a reader
  with default options reads a named file with today's roles (planted names_v2 default fails)
- [X] T011 [US2] In T009: a foreign-named file gives today's roles and today's message (no sentence)

## Phase 5: User Story 3 - The drum track stays the drum track (P2)

- [X] T012 [US3] Channel 10 rule in src/midi/smf.cpp: on channel index 9 a named role is used only when it is Drums or
  Percussion; covered in T002 ("lead" on channel 10 stays drums and is not listed; "percussion" is percussion)

## Phase 6: Polish

- [X] T013 Comments in smf.h and song_open.h name MG-4177 and the readers rule (contracts/role-reading.md)
- [X] T014 [round 2] Build mg_core_tests and the studio test runner (new GUI test file: configure), `ctest -N`, then
  `^(core\.mg4177_import_roles|test_mg4177_import_roles|core\.release_velocity_round_trip|core\.lanes.*|test_import_preview|test_import_damaged|test_import_estimate)$`
- [X] T015 Write the converge table (FR, SC, AC to code line and assertion) in the converge commit

## Dependencies

T002-T004 first; T005-T008 need T004; T009 needs T007; T010-T012 extend T002 and T005; T014 last.

## Phase 7: Convergence

Written on 2026-12-23 after an independent reader's finding, not yet compiled or run. Boxes close with the run.

- [X] T016 Keep the melodic role of a track named drums or percussion off channel 10, list it in
  `ImportReport.drumNamesOffChannel10` and leave it out of the bass by register (src/midi/smf.cpp, src/midi/song_open.cpp)
  per FR-014, FR-008 (contradicts)
- [X] T017 Name those tracks with role and channel in the import message (src/gui/mainwindow.cpp) per FR-014 (missing)
- [X] T018 Core test: names Drums, percussion, Drums 2 and kit off channel 10, on it, and both; same notes and channels as
  `program_v1`, no validation error, both lists; one file track on channels 1 and 10; bass by register; planted drum role
  off channel 10 and planted move to channel 10 (tests/core_standalone/mg4177_import_roles_check.cpp) per FR-015, SC-006 (missing)
- [X] T019 Studio window test: import, store, close, open again for off, on and both; the store refuses a drum role off
  channel 10 (tests/gui/test_mg4177_import_roles.cpp) per US4/AC1, US4/AC2, US4/AC3, SC-006 (missing)
- [X] T020 Run T014's regex plus `test_document_workspace`, then once with
  spec-handover/planted-4177-drum-role-any-channel.patch: both MG-4177 tests must be red per SC-006 (partial)

Run on 2026-12-23 in trial/reader-fixes-1 (4b33fa6408): converge.md, "Run".
