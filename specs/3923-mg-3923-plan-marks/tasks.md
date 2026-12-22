# Tasks: The song's plan comes back from its MIDI file (MG-3923)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac05_plan_fields_round_trip_midi`)

## Phase 1: Setup

- [ ] T001 Record in the commit that MG-2723's plan marks are reused (research.md) and that no committed golden is a studio `--song-marks` export of a song with sections or motifs (grep tests/ for song-marks hashes)

## Phase 2: User Story 1 - The plan comes back from the file (P1)

**Goal**: `studio export --song-marks` writes the plan; the import restores it.
**Independent Test**: plan_marks_roundtrip_check.

- [ ] T002 [US1] Write tests/cli/studio/export/plan_marks_roundtrip_check.cpp (in process, pattern of atomic_export_check.cpp): a project from `<song.mgl>` whose head version is given four sections (distinct label, type, bars, energy, tension), two motifs and chords by a manual edit; (1) `studio export --format mid --song-marks`, readSmf + smfToComposition: chords, sections (label, type, startBar, bars, energy, tension), motifs and track roles equal the source exactly; (2) `--format mid` without marks equals `writeSmf(compositionToSmf(score, V3))` of the head score; (3) one mg:section mark's JSON broken in the bytes: 1 `import.plan_mark_ignored` warning and the other three sections kept; (4) planted `energy-dropped`: the read-back with each energy set to 0.5 is refused by the comparison; print `plan_marks_roundtrip_check: OK`
- [ ] T003 [US1] Register `backlog.cap_0502.ac05_plan_fields_round_trip_midi` in tests/core/CMakeLists.txt beside atomic_export_check (links mg_studio_cli and mg_core; PASS "plan_marks_roundtrip_check: OK", TIMEOUT 600) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T004 [US1] In src/cli/studio/studio_album_export.cpp: with `songMarks`, call `midi::addPlanMarks(score, file)` after addSongMarks for `--format mid`, and set `opt.planMarks = songMarks` for `--format package`; change the `song_marks` option description to name sections (energy, tension) and motifs
- [ ] T005 [US1] Regenerate the generated catalogues with cmake/regen_generated.cmake and commit the changed files

## Phase 3: Polish

- [ ] T006 Build mg_core_tests and the CLI; run the feature test and the touched-area tests (quickstart.md: studio, export, r8_450, catalog, production); record the outcomes in tasks.md notes

## Dependencies

T001 -> T002 -> T003; T004 -> T005; all -> T006.

## Implementation Strategy

Test and the studio change in one build.
