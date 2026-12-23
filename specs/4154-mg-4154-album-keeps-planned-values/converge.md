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

## Run on the shared build q-try-9ad061f557 (2026-12-22)

Log: C:/GIT/MidiGenesis/scratchpad/spec-ahead-1/q-try-9ad061f557-tests.log. `cli\.studio\.album_planned_`: 4 of 4 passed (cases, old_album, help, together); the four planted faults
(:182, :245, :274, :324) are steps of these runs and were rejected.

| Item | Result |
|------|--------|
| FR-001..FR-005, FR-007, FR-008, SC-001..SC-003 | met: the four tests pass |
| FR-006 / AC-4 | partial: the output schema of `album stage` declared `plan` as an array without `items`, so core.r6_studio_catalog_schema failed ("arrays must declare items"). Fixed in d6d2b6a826 (src/cli/studio/studio_album_stage.cpp:119), compiled in the second round: T016 |

Open: T015 (catalog pages from a build that holds this branch) and T016.
