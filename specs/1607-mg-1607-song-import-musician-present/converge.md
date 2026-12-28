# Converge: MG-1607 (song import, what the musician is told)
Date: 2026-12-24. Commit: 138344177f on feat/group-16-midi-export (group 16, part A). Outcome: PART.
Done: US1 (a zip archive is refused with what to do) and US5 (limit errors give the value and the limit).
Open: US2 (import report kinds, T012-T017), US3 (tempo reported, T005), US4 (notation note, T018-T019), US6 (bass key weight,
T020) and the studio display; T009 is written with a deviation (below) and is not run.
Deviations: T003/T004 asked for a Qt test; the zip refusal is checked through the released midigenesis_ws instead
(tests/cli/ws_paths/import_zip_refused.cmake, registered as backlog.cap_0222.ac01_unsupported_zip_actionable). T009 keeps
the MG-2445 code ws.import.too_large and adds the file's size in bytes beside the 256 MiB limit, instead of a new
ws.import.read text (a 256 MiB file is not made in a test).
Logs: C:/GIT/MidiGenesis-tmp/group-logs/g16/t2.log, t6.log, final.log; planted run
C:/GIT/MidiGenesis-tmp/spec-handover/red-g16-plants.log with planted-1607-zip-and-limit.patch.

| Item | Caller from a product entry point | Registered gate test (ctest name) | Result |
|---|---|---|---|
| US1 AC1, AC2 | `midigenesis_ws import FILE --into DIR` -> ws_cli cmdImport zip check | backlog.cap_0222.ac01_unsupported_zip_actionable (.zip, renamed .mid, .mxl, empty archive; no folder left; song beside it byte-identical) | Passed; red under the plant |
| US5 AC1 | audio::renderFrames, fluidsynth render, validateComposition, readMusicXml (size, elements, bars) | backlog.cap_0222.ac06_limit_messages_give_values; core.musicxml_import_bad_files (message updated, T011) | Passed; red under the plant |
| US2, US3, US4, US6 | not built | none | open |
