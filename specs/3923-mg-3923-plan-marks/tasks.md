# Tasks: The song's plan comes back from its MIDI file (MG-3923)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac05_plan_fields_round_trip_midi`)

## Phase 1: Setup

- [x] T001 Record in the commit that MG-2723's plan marks are reused (research.md) and that no committed golden is a studio `--song-marks` export of a song with sections or motifs (grep tests/ for song-marks hashes)
  Note: Done: MG-2723's plan marks (src/midi/plan_marks.cpp) are reused (research.md). Goldens: the only test using --song-marks besides this one is tests/cli/studio/export/studio_export_production.cmake, which checks text, not a committed hash of a song with sections or motifs.

## Phase 2: User Story 1 - The plan comes back from the file (P1)

**Goal**: `studio export --song-marks` writes the plan; the import restores it.
**Independent Test**: plan_marks_roundtrip_check.

- [x] T002 [US1] Write tests/cli/studio/export/plan_marks_roundtrip_check.cpp (in process, pattern of atomic_export_check.cpp): a project from `<song.mgl>` whose head version is given four sections (distinct label, type, bars, energy, tension), two motifs and chords by a manual edit; (1) `studio export --format mid --song-marks`, readSmf + smfToComposition: chords, sections (label, type, startBar, bars, energy, tension), motifs and track roles equal the source exactly; (2) `--format mid` without marks equals `writeSmf(compositionToSmf(score, V3))` of the head score; (3) one mg:section mark's JSON broken in the bytes: 1 `import.plan_mark_ignored` warning and the other three sections kept; (4) planted `energy-dropped`: the read-back with each energy set to 0.5 is refused by the comparison; print `plan_marks_roundtrip_check: OK`
  Note: Done: tests/cli/studio/export/plan_marks_roundtrip_check.cpp, cases (1)-(4) as listed. 2026-12-22 fix: the test kept no motif of the fixture's THEMEs, so the clean read back ignored 128 motif-note marks; it now keeps the song's motifs, clears motif names the song does not define, and asserts 0 ignored marks on the clean read back.
- [x] T003 [US1] Register `backlog.cap_0502.ac05_plan_fields_round_trip_midi` in tests/core/CMakeLists.txt beside atomic_export_check (links mg_studio_cli and mg_core; PASS "plan_marks_roundtrip_check: OK", TIMEOUT 600) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note: Done: tests/core/CMakeLists.txt:1195-1197 and core-step-dropped-tests.tsv:303.
- [x] T004 [US1] In src/cli/studio/studio_album_export.cpp: with `songMarks`, call `midi::addPlanMarks(score, file)` after addSongMarks for `--format mid`, and set `opt.planMarks = songMarks` for `--format package`; change the `song_marks` option description to name sections (energy, tension) and motifs
  Note: Done: src/cli/studio/studio_album_export.cpp:303 addPlanMarks for mid, :385 opt.planMarks for package, :1355 description. File not created by this group (noted in the report).
- [ ] T005 (2026-12-30: the catalogues on main are current; governance.r6_studio_catalog_docs Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) [US1] Regenerate the generated catalogues with cmake/regen_generated.cmake and commit the changed files
  Note: Not done on the branch that built this; done on main since. The cmake/regen_generated.cmake header says agents no longer regenerate catalogues on group branches; the lead regenerates on main. Until then governance.r6_studio_catalog_docs fails on tests/resources/generated/reference/cli/command-catalog.md (the song_marks description).

## Phase 3: Polish

- [x] T006 Build mg_core_tests and the CLI; run the feature test and the touched-area tests (quickstart.md: studio, export, r8_450, catalog, production); record the outcomes in tasks.md notes
  Note: Done 2026-12-22: built mg_core_tests and the CLI; the feature test passes after the T002 fix (run directly, then in the 11-test cap_050x rerun); touched-area run t4 green apart from governance.r6_studio_catalog_docs, which waits on T005.

## Dependencies

T001 -> T002 -> T003; T004 -> T005; all -> T006.

## Implementation Strategy

Test and the studio change in one build.
