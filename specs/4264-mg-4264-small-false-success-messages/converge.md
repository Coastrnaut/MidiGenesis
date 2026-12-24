# Converge: MG-4264

By reading, on 2026-12-23, on branch feat/mg-4262-4278-together at 7bd3c24eca. "Met" means that the code does it and a named test asks for it. Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason.
 "Open" rows cannot be decided by reading.

Short names: `script` = tests/cli/small_messages.cmake (`cli.small_messages`); `midi check` = tests/core_standalone/song_open_check.cpp, `leftOut` :651
(`backlog.mg_4264.left_out_tracks_are_named`); `song check` = tests/cli/studio/song/song_flow_check.cpp (`core.r6_studio_song_flow`). Planted faults
are the files planted-4264-NAME.patch, kept outside the repository.

| Item | State | Where it is met | Test [planted fault] |
|---|---|---|---|
| FR-001 chart: every left-out track | met | src/midi/smf.cpp:161-235 (names, sentence); src/mgl/chart_import.cpp:92, :771; src/cli/main.cpp:2770 | script part 1 :69; midi check [chart-import-silent] |
| FR-002 album: the same names | met | src/midi/song_open.cpp:197; `songWarnings` in src/workspace/legacy_import.cpp:148, used at src/cli/studio/studio_album_export.cpp:989 | script part 1 :69 [add-track-silent] |
| FR-003 a listed part without a note | met | src/arrange/song_from_source.cpp:429-442, four reasons | script part 2 :108-148 [role-missing-silent, wrong-reason] |
| FR-004 unused words, only for the built-in planner | met | src/cli/studio/studio_song.cpp:708-709, catalog :1008 | script part 3 :150; song check :358 (targets), :476 (a model's plan) [unused-words-silent] |
| FR-005 the fill is not in the plan file | met | src/cli/mgl_cli.cpp:1015 and the sentence below it; help :107 | script part 4 :166-199 [fill-silent, fill-note-always] |
| FR-006 a score part without music | met | src/export/musicxml_import.cpp:332, :377-386: a part counts only when it has a bar | script part 5 :201-245, `hollow` :237 for a part without a bar [score-part-silent, part-without-bar] |
| FR-007 good replies keep their bytes | **open** | every field and line is made only in the case it is about | each part of the script has a good case without the text; the comparison of whole replies is T018 |
| FR-008 songs and exit codes as before | **open** | no code that makes notes was changed | the script checks exit code 0; T018 |
| FR-009 pages | met | docs/cli/README.md (`chart-import`, `song-from-source`, `score-check`, `studio song create`, `studio album add-track`), docs/mgl/README.md:165 | the catalog tests, after the generated files are renewed (T014) |
| FR-010 only names and words of the person | met | smf.cpp:166 (readable, at most 128 bytes for each name, 256 names); the other messages are made of labels and names of the file and words of the request | midi check :685-686 (300 tracks), unreadable name |
| SC-001 every missing thing named | met | as FR-001 to FR-006 | script, midi check |
| SC-002 a test for each message, red before | met; green run open | as FR-001 to FR-006 | script. The program of before gives 22 failures (red log of 2026-12-23); the case `hollow` came later and was never run |
| SC-003 good replies equal | **open** | as FR-007 | T018 |
| US1/AC1, US1/AC2, US1/AC3 | met | as FR-001, FR-002 | script part 1 |
| US1/AC4, US2/AC3, US3/AC2, US4/AC2, US5/AC3 (the same bytes) | **open** | as FR-007 | the good case of each part; T018 |
| US2/AC1, US2/AC2 | met | as FR-003 | script part 2 |
| US3/AC1, US3/AC3 | met | as FR-004 | script part 3; song check :476 |
| US4/AC1 | met | as FR-005 | script part 4 |
| US5/AC1, US5/AC2 | met | as FR-006 | script part 5 (`score-check`, `validate`) |
| Edge cases: damaged track, unreadable name, hundreds of tracks | met | smf.cpp:160-235 | midi check |
| Edge cases: a role twice, a role only in a fill, an engine without room | met | song_from_source.cpp:429-442 | script :123, :138 |
| Edge cases: targets, a fill without effect | met | studio_song.cpp:700-709; mgl_cli.cpp:1015 | song check :358; script :177 |
| Edge cases: a part twice, without a name, without a bar, only rests | met | musicxml_import.cpp:377-386 | script :227, :237 |
| Ledger AC-1 | met | FR-001, FR-002 | [chart-import-silent, add-track-silent] |
| Ledger AC-2 | met | FR-003 | [role-missing-silent] |
| Ledger AC-3 | met | FR-004 to FR-006 | script parts 3 to 5 |
| Ledger AC-4 | **open** | FR-007 | T018 |

## Gaps

- No build, no test, no planted fault was run on this branch (T015, T016, T021, T022).
- `midigenesis mgl decompile FILE.mid` says nothing about left-out tracks. That is outside this feature; the reader put it on the backlog.
