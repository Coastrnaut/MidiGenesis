# Tasks: Exported MIDI says who made it, under which licence, what it lost and what it cannot carry (MG-2120)

**Input**: `specs/2120-mg-2120-exported-midi-or-package-system-present/`
**Tests**: requested by the acceptance (four named backlog tests).

## Phase 1: Setup

- [x] T001 Register program `export_marks_check` (tests/core_standalone/export_marks_check.cpp) in tests/core/CMakeLists.txt and the four tests `backlog.cap_0503.ac01_mark_ai_involvement_exported_file`, `backlog.cap_0503.ac02_show_losse_midi_export`, `backlog.cap_0503.ac03_show_midi_carrie_no_timbre`, `backlog.cap_0503.ac04_show_polymeter_known_limit` running tests/cli/studio/export/export_marks.cmake (in tests/cli/CMakeLists.txt, inside `if(TARGET midigenesis_studio_core)`)

## Phase 2: User Story 1 - Licence (P1)

- [x] T002 [US1] Add `licence` to `AiProvenanceMark` (text ends in `; licence=<text>`, `;` written as `,`), `addLicenceToSmf(licence, smf)` (FF 02 at tick 0 on the conductor track, before the FF 01 mark) in include/midigenesis/export/ai_provenance.h and src/export/ai_provenance.cpp
- [x] T003 [US1] MusicXML `<rights>` and package MIDI files with the licence: `licence` in `ScoreOptions`/`BundleOptions` in include/midigenesis/export/package.h and src/export/package.cpp (no change when empty)
- [x] T004 [US1] Import: the first FF 02 text becomes `metadata["licence"]`, not counted as unsupported, in src/midi/smf.cpp
- [x] T005 [US1] `studio export --licence TEXT` ("1..256 bytes UTF-8"; else `studio.usage.licence`, exit 2) for mid, musicxml, package in src/cli/studio/studio_core.cpp and src/cli/studio/studio_album_export.cpp (result `licence`; schema updated)
- [x] T006 [US1] Mode `licence` of export_marks_check (mark + licence file written to a path; import keeps both) and the ac01 part of export_marks.cmake (`mg_oracle_smf --dump`: mark text and copyright event; studio mid and package exports with `--licence`; wrong format refused)

## Phase 3: User Story 2 - Losses checked by an independent reader (P1)

- [x] T007 [US2] ac02 part of export_marks.cmake: `studio export --format mid --export-report` of tests/fixtures/r6_export/planted.mgproj (same-key overlaps), then `mg_oracle_smf --spans`; each `same_pitch_overlap` item's earlier note ends at its reported tick; counts equal; a planted extra item fails (mode `planted_loss` of export_marks_check compares a report and a spans dump) (done: the planted extra item is compared in export_marks.cmake itself, so no C++ `planted_loss` mode was needed)

## Phase 4: User Story 3 - Notices (P2)

- [x] T008 [US3] `ExportNotice` and `exportNotices()` (codes `midi_no_timbre`, `polymeter`, contract texts) in include/midigenesis/export/ai_provenance.h / src/export/ai_provenance.cpp
- [x] T009 [US3] `## Known limits` in the DAW import checklist (src/export/production_midi.cpp), `notice:` lines in `midi-export` (src/cli/main.cpp), `notices` in the studio export result for mid and production (src/cli/studio/studio_album_export.cpp)
- [x] T010 [US3] Polymeter limit paragraph in docs/mgl/README.md
- [x] T011 [US3] ac03 and ac04 parts of export_marks.cmake: notices in midi-export output, checklist and studio result; polymeter statement in docs/mgl/README.md

## Phase 5: Polish

- [x] T012 Build; run the four new tests and the export, ai_provenance, midi round-trip, studio export and CLI catalog tests; regenerate any generated CLI reference the new option changes (2026-12-19: backlog.cap_0503.ac01..ac04 pass; catalogs, CLI reference and studio client regenerated; product guards pass after the honesty reason)

## Dependencies

T001 first; US1, US2, US3 independent except T002 before T008 (same files); T012 last.
