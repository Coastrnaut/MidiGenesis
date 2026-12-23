# Converge: MG-4117 (by reading, 2026-12-22)

Code read at the branch tip 93225af582. The build and the test run are with the integrator (a77, integ/w1-batch-q-try); T015
(generated pages) and T017 (build and tests) stay open until they pass. Test regex:
`cli\.studio\.album_versions_|album_stage` (the MG-3823 test core.*album_stage_command* is edited for version 3).

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 / AC-1 | src/composer/album_stage.cpp:271-288 songSources: the bible of the first album revision whose track stored that song version; src/composer/album_stage.cpp:301 else `unknown`; src/cli/studio/studio_album_stage.cpp:71 used for every record | tests/cli/studio/album_versions/album_versions_check.cpp:208 bibleDefect empty after one bible change; :221 after an edit the edited song names the new bible |
| FR-002 / AC-2 | src/composer/album_stage.cpp:298-300 realised songs need a version; src/composer/album_stage.cpp:65 writes `song_version`; src/composer/album_stage.cpp:164 the reader requires it | tests/cli/studio/album_versions/album_versions_check.cpp:248 versionsDefect empty; :222 the edited version is named; :271 one version changed |
| FR-003 / AC-2 | src/composer/album_stage.cpp:116-117 `album_head`, `songs_read`; src/cli/studio/studio_album_stage.cpp:94 `songs_note` when the album revision is not the head | tests/cli/studio/album_versions/album_versions_check.cpp:249 head and songs_read; :251 no note at the head; :278-280 older revision: head named and the note |
| FR-004 / AC-3 | src/cli/studio/studio_album_stage.cpp:27 checkRecord (refusals usage, holdout, io.read, the reader's codes); src/cli/studio/studio_core.cpp (--check mapping and album_stage.* exit 5) | tests/cli/studio/album_versions/album_versions_check.cpp:298-299 readable, 0 projects opened, /3, 4 songs; :305 cut: truncated; :314 changed: digest_mismatch; :317-323 usage, io.read, no_persistent_store |
| FR-005 / AC-4 | src/composer/album_stage.cpp:376-385 reads /1, /2, /3; src/composer/album_stage.cpp:411-417 other_bible rule unchanged for /1 and /2 | tests/cli/studio/album_versions/album_versions_check.cpp:383 versions 1 and 2 readable; :390, :396 relabelled refused; :401 v2 with another bible still refused |
| FR-006 | src/composer/album_stage.cpp:113 writes /3; src/composer/album_stage.cpp:320-337 field list; src/cli/studio/studio_album_stage.cpp:140-147 help names the schema and fields | tests/cli/studio/reports/album_stage_command_check.cpp:206 help and the version 3 record agree both ways |
| FR-007 / SC-005 | planted copies in the test | tests/cli/studio/album_versions/album_versions_check.cpp:214 today's bible everywhere; :255 and :257 receipt without version; :261 record without head; :330 parse-only checker; :390 v1 as v2 (5 of 5, plus :396) |
| FR-008 | in-process studio, memory store, synthetic fixtures (tests/fixtures/album_stage/planted) | no provider in tests/cli/studio/album_versions/album_versions_check.cpp |
| SC-001 | as FR-001 | tests/cli/studio/album_versions/album_versions_check.cpp:208 (old song: old bible, new song: new bible) |
| SC-002 | as FR-002 | tests/cli/studio/album_versions/album_versions_check.cpp:248, :271 |
| SC-003 | as FR-004 | tests/cli/studio/album_versions/album_versions_check.cpp:299, :305, :314 |
| SC-004 | as FR-005 | tests/cli/studio/album_versions/album_versions_check.cpp:383 |

Findings: none beyond the open T015 and T017. tasks.md unchanged.

## Run on the shared build q-try-9ad061f557 (2026-12-22)

Log: C:/GIT/MidiGenesis/scratchpad/spec-ahead-1/q-try-9ad061f557-tests.log. `cli\.studio\.album_versions_|album_stage`: 6 of 6 passed (bible, versions, check, old, and
backlog.mg_3823.ac01_album_stage_command, backlog.mg_3824.ac01_album_stage_planted_cases); the planted faults of FR-007 are
steps of these runs and were rejected.

| Item | Result |
|------|--------|
| FR-001..FR-004, FR-006..FR-008, SC-001..SC-005 | met: the six tests pass |
| FR-005 / AC-4 | partial: album.stage_contract (MG-1161, not in the regex) planted /3 as unknown and failed (Windows list rechecks/mac-list-on-windows.md); now /4, bcf578fcd2: T018 |
| FR-006 interface index | governance.interface_index missed the row mg.album.stage/3; written in 37a68e2cab (mg_repo_check interface-index --write on this tree, 0 defects) |

Open: T015 (catalog pages from a build that holds this branch), T017 (the second-round ctest), T018.
