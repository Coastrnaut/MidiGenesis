# Converge: MG-4154 (by reading, 2026-12-22)

Code read at the branch tip 93225af582. The build and the test run are with the integrator (a77, integ/w1-batch-q-try); T015
stays open until they pass. Test regex: `cli\.studio\.album_planned_`.

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 / AC-1 | src/workspace/album_store.cpp:190 keeps the stored slot (no overwrite); :232 stores `SongValues{track.key, tempo, energy, songVersion}` in the song's transaction | tests/cli/studio/album_planned/album_planned_check.cpp:174 FX-A2-F planned 110, song 114; :186 FX-A3-F planned G major, song A major |
| FR-002 | src/workspace/album_store.cpp:194 a new slot takes the song's values as plan; :232 adds them as the song's | tests/cli/studio/album_planned/album_planned_check.cpp:299 five: planned == song, no difference |
| FR-003 | src/composer/album.cpp:694-699 `differs` key and tempo; src/cli/studio/studio_album_export.cpp:987 add-track `plan` | tests/cli/studio/album_planned/album_planned_check.cpp:160 plan names the new song version; :171 casesDefect empty in each case |
| FR-004 / AC-2 | src/composer/album.cpp:689-690 a filled track without song values: song = stored, planned unknown; :713 `"unknown"` | tests/cli/studio/album_planned/album_planned_check.cpp:220-222 old album bytes and hash unchanged; :234 oldDefect empty; :241 planned slot keeps 92 |
| FR-005 / AC-3 | src/cli/studio/studio_album_stage.cpp:144 the KEY line sentence | tests/cli/studio/album_planned/album_planned_check.cpp:270 helpDefect empty |
| FR-006 / AC-4 | src/cli/studio/studio_album_stage.cpp:80-87 `plan` list with `line` | tests/cli/studio/album_planned/album_planned_check.cpp:305 one entry per track; :308 togetherDefect empty; :312-313 two: 110/114 and the line |
| FR-007 / SC-003 | planted copies in the test | tests/cli/studio/album_planned/album_planned_check.cpp:182 overwritten plan rejected; :245 planned claimed for old track rejected; :274 help without sentence rejected; :324 entry without song_version rejected (4 of 4) |
| FR-008 | the test uses the in-process studio and synthetic fixtures (tests/fixtures/album_stage/planted) only | no provider in tests/cli/studio/album_planned/album_planned_check.cpp |
| SC-001 | as FR-001/FR-003 | tests/cli/studio/album_planned/album_planned_check.cpp:190 checked == 14 |
| SC-002 | as FR-004 | tests/cli/studio/album_planned/album_planned_check.cpp:222, :234 |

Findings: none beyond the open T015 (build, regenerated catalog pages, ctest). tasks.md unchanged.
