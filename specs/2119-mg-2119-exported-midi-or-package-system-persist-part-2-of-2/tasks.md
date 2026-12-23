# Tasks: Exports keep what they drop today, part 2 of 2 (MG-2119)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/marks-and-report.md, quickstart.md

**Feature regex**: `^backlog\.cap_0502\.ac0[13456]_`. The AC-6 test name is provisional, for the lead to confirm.

**Touched-area regexes**:
- `^(core\.|backlog\.mg3524\.|cli\.r6_export_report|cli\.studio\.)`;
- `ctest --preset agent-ninja-product`, because tests/ and CMake files change.

**Planted faults**:
- `silent-key`
- `program-first`
- `partial-write`
- `energy-dropped`
- `touch-neighbour`

**Parts**: one phase per proposed id, MG-2119a..e, allocated by the lead. MG-2119a shares src/export/package.cpp with MG-2118a/b.

## Phase 1: Setup

- [ ] T001 Re-check the goldens before any change, and record the result in the part's commit. Look in tests/fixtures and the tests
  CMakeLists for committed MusicXML hashes, and for MIDI hashes made with song marks. Expected: none. Name any golden found.

## Phase 2: User Story 1 - the score keeps or reports (MG-2119a, P1)

- [ ] T002 [US1] Add report items in the key-change loop of toMusicXml (src/export/package.cpp, about line 406). Write no new score
  bytes.
  - A change replaced by a later change in the same bar: `key_change` / `dropped`, detail "replaced by a later key change in bar N".
  - A change whose keyXml equals the bar before: `key_change` / `changed`, detail "same signature as before; written as no change".
- [ ] T003 [US1] Write tests/core_standalone/musicxml_keeps_or_reports_check.cpp. The song has:
  - 3 tempo changes, one of them mid-bar;
  - key changes at bars 3 and 5, plus a second change at bar 5;
  - a doubled note;
  - a note that lasts 2 bars.

  Read the score back with readMusicXml and check, per plan §a:
  - every tempo is there;
  - the bar 3 and bar 5 keys are there;
  - the first bar 5 change is reported `dropped`;
  - both copies of the doubled note are there;
  - the tied parts add up to the note's length.

  Planted fault `silent-key`.
- [ ] T004 [US1] Register `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports` in tests/core/CMakeLists.txt with
  PASS_REGULAR_EXPRESSION "musicxml_keeps_or_reports_check: OK" and TIMEOUT 120.

## Phase 3: User Story 3 - atomic export (MG-2119c, P1)

- [ ] T005 [US3] Write tests/cli/studio/export/atomic_export_check.cpp, linking mg_studio_cli as export_take_check does (see
  tests/core/CMakeLists.txt:1171).
  - For each of the save steps Create, Write, Flush and Replace, set Host::ExportFaults::outputSave and run a studio export of a .mid
    and of a .musicxml over existing files. The old bytes must stay, and no `.*.tmp` file may be left.
  - With no fault, the new file must be complete.
  - The log names core.util_save_atomic_kill for the kill case, and the bundle (package) path's existing MG-1041 replace tests plus T014's
    failAfterFile points for the package export.
  - Planted fault `partial-write`.
- [ ] T006 [US3] Register `backlog.cap_0502.ac04_atomic_export` in tests/core/CMakeLists.txt.
- [ ] T007 [US3] Grep src/export and src/cli/studio for export writes that do not go through midi::writeFileAtomic or saveAtomic
  (`std::ofstream`, `fopen`). Move any that are found onto writeFileAtomic in this part, or record "none found" in the commit.

## Phase 4: User Story 2 - bank order and role (MG-2119b, P2)

- [ ] T008 [P] [US2] Write tests/core_standalone/bank_order_roundtrip_check.cpp, per plan §b.
  - Track 1: program 49 with the stored controls in the order program, CC32 2, CC0 1.
  - Track 2: a drum track with a bank.
  - The written order must be CC0, CC32, program.
  - Import and re-export must give equal bytes.
  - The imported role must equal the exported one.
  - Planted fault `program-first`.
- [ ] T009 [US2] Register `backlog.cap_0502.ac03_bank_select_before_program`. Change src/midi/smf.cpp (V3 only, about lines 606-620)
  only if T008 fails, and say which case failed.

## Phase 5: User Story 4 - plan fields (MG-2119d, P2)

- [ ] T010 [US4] Add the mg:section and mg:motif marks to src/midi/song_marks.cpp and include/midigenesis/midi/song_marks.h.
  - addSongMarks writes `mg:section` at each section start, with sorted keys: bars (int > 0), energy (0..1), label, and tension
    (0..1, only when declared), type.
  - addSongMarks writes `mg:motif` at tick 0 for each motif, in c.motifs order: degrees, durations (the same length as degrees),
    id (unique), provenance.
  - isSongMark recognises both kinds.
- [ ] T011 [US4] Add readPlanMarks to src/midi/song_marks.cpp and call it from src/midi/smf.cpp beside readChordMarks (about line
  1000).
  - The mg:section marks replace the sections taken from the plain markers.
  - The mg:motif marks set c.motifs.
  - A mark that cannot be read warns `import.plan_mark_ignored`, giving its text, track and tick.
- [ ] T012 [US4] Write tests/core_standalone/plan_marks_roundtrip_check.cpp. Check three things:
  - with song marks on, the chords, sections (energy and tension), motifs and roles are equal after the round trip;
  - with song marks off, the bytes equal compositionToSmf alone;
  - a malformed mark gives the warning.

  Planted fault `energy-dropped`.
- [ ] T013 [US4] Register `backlog.cap_0502.ac05_plan_fields_round_trip_midi`.

## Phase 6: User Story 5 - neighbours and section names (MG-2119e, P3)

- [ ] T014 [P] [US5] Write tests/core_standalone/bundle_neighbour_check.cpp.
  - Set up the bundle "song" with the neighbours "song 2", "song.previous-x", "song.partial-x", and "Song" where the volume tells it
    apart from "song".
  - Fail the bundle at each `failAfterFile` point and with a rename fault. Hash every neighbour's files before and after: they must
    be equal.
  - sectionClips must give "Verse/1" and "Verse:1" different folder keys.
  - parseClips must refuse a list with both names, as `duplicate name`.
  - Planted fault `touch-neighbour`.
- [ ] T015 [US5] Register `backlog.cap_0502.ac06_replace_keeps_similar_folder` (provisional name; the lead confirms it). Change
  src/export/bundle_recovery.cpp or src/export/production_midi.cpp only if T014 fails.

## Phase 7: Polish

- [ ] T016 Run the feature regex, the touched-area regexes and agent-ninja-product through the test pool, and report per part. No
  provider calls and no metric rows.

## Dependencies

- T001 runs first.
- Each phase can run on its own.
- MG-2119a (T002) must follow or share a slot with MG-2118a/b in package.cpp.
- T016 runs last.

## Parallel example

T008 and T014 touch different files and can run together.

## Implementation strategy

MVP: MG-2119a and MG-2119c (the P1 parts). Then b, d and e.
