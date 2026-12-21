# Tasks: Song import keeps the source track of every part (MG-2177)

**Input**: spec.md, plan.md, data-model.md, contracts/song-source-track.md, quickstart.md
**Tests**: requested by the ledger acceptance (`backlog.cap_0541.ac01_import_map_names_source_track`).

## Phase 1: Foundational (blocks both stories)

- [ ] T001 Add `int sourceTrack = -1;` to `Track` with a comment ("0-based SMF track index the part was imported from;
  -1 when not imported; saved as source_track only when set") in include/midigenesis/core/score.h
- [ ] T002 Save `"source_track"` only when `sourceTrack >= 0`; on load accept it only as an integer in 0..65535, else
  `schema.range` "track source_track must be 0..65535", in src/core/score.cpp

## Phase 2: User Story 1 - hanging-note finding names the file track (P1)

**Independent test**: `backlog.cap_0541.ac01_import_map_names_source_track`

- [ ] T003 [US1] Add `struct ImportSourceTrack { StableId part; int smfTrack; std::string name; }` and
  `std::vector<ImportSourceTrack> sourceTracks` to `ImportReport` in include/midigenesis/midi/smf.h
- [ ] T004 [US1] In `smfToComposition` set `sourceTrack = ti` on every created part (channel parts and kept empty lanes)
  and append the report entry with the SMF track name, in src/midi/smf.cpp
- [ ] T005 [US1] In `hangingNotes` restrict candidates to parts whose `sourceTrack` equals the warning's track when any
  part carries a source track; add extra `source_track` and (from the report map) `source_track_name`; append
  " (source track K 'name')" to the message (name left out when empty), in src/shell/inspector.cpp
- [ ] T006 [US1] Add mode `source_track` to tests/core_standalone/inspector_findings_check.cpp: planted format 1 file
  (conductor; "bass" with a note at tick 0 to its end; "keys" with a dangling note-on at tick 0), check the report map,
  the finding (source track 3 "keys", the keys note located), and the split-track case (no part named)
- [ ] T007 [US1] Register `backlog.cap_0541.ac01_import_map_names_source_track` (PASS_REGULAR_EXPRESSION
  "inspector_findings_check: OK") in tests/inspector_findings.cmake and add its row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)

## Phase 3: User Story 2 - the map is kept with the song (P2)

- [ ] T008 [US2] In the same test mode: save the imported song and load it back (source tracks equal); a song made
  without import saves with no `source_track` key; a saved value of -1, 70000 and "2" is refused with `schema.range`,
  in tests/core_standalone/inspector_findings_check.cpp
- [ ] T009 [P] [US2] Report a changed `sourceTrack` as the "source" difference in src/workspace/version_diff.cpp and as
  "source route changed" in src/workspace/chart_refresh.cpp

## Phase 4: Polish

- [ ] T010 Build `mg_core_tests` (and the touched libraries) through the build token; run the quickstart regex plus
  the import tests (`smf|import`) and fix any golden that changed only because imported songs gain `source_track`
- [ ] T011 Check the interface index and test honesty governance tests (`^governance\.(interface_index|r6_test_honesty)$`)

## Dependencies

T001-T002 → T003-T007 → T008-T009 → T010-T011. T009 is independent of T005-T008.
MVP: Phases 1-2.
