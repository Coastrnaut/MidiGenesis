# Tasks: MG-1607 the import tells the musician what it did, in numbers and places

**CTest regex**: `^backlog\.cap_0222\.ac0[1235-7]_`
(six tests: `ac01_unsupported_zip_actionable`, `ac02_import_report_by_kind`, `ac03_implausible_tempo_reported`, `ac05_inferred_notation_shown`,
`ac06_limit_messages_give_values`, `ac07_bass_role_by_register`; AC-4 and AC-8 have no separate test, they are `ac02`)
**Area regex**: `^(backlog\.cap_0220|backlog\.cap_0593|backlog\.mg_3525|core\.musicxml|core\.audio|core\.util_|core\.r6_smf_plausibility|cli\.r6_smf_plausibility|cli\.studio|test_chunked_render|test_ws_cli)`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the named test fail):
- `planted-generic-zip` (ac01): skip the signature check in ws_cli.cpp -> `.zip` gives `ws.import.format`, the renamed `.mid` gives `ws.import.read`.
- `planted-zip-leaves-folder` (ac01): create the target before the check -> the "no new folder" check fails.
- `planted-merged-kinds` (ac02): emit one `meta` kind for all meta types -> the two-meta-types check fails (ledger fail text).
- `planted-no-places` (ac02): leave `places` empty -> the track-and-tick check fails (AC-8 fail text).
- `planted-clamped-tempo` (ac03): clamp the tempo to 1000 BPM in smf.cpp -> the kept-as-written check fails.
- `planted-silent-notation` (ac05): estimate the key without adding the note -> the note check fails ("applied without being shown").
- `planted-no-numbers` (ac06): restore "render exceeds maximum duration" -> the value-and-limit check fails.
- `planted-flat-bass-weight` (ac07): use weight 1.0 for the bass role in key_estimate.cpp:93 -> the estimates-differ check fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token (`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release`)

## Part A

### Phase 2: User Story 1 - A zip file says what to do (P1)

- [ ] T002 [US1] In src/cli_ws/ws_cli.cpp `cmdImport` (line 991), before the format check at line 1005: when a positional file is given, read its first 4 bytes (a missing or shorter file falls through to the existing errors); on `PK\x03\x04` return `refuse(c, {"ws.import.zip", "'<file name>' is a zip archive, which is not imported; unzip it and import each .mid, .musicxml, .mgproj or .mgl file (a .mgarchive opens with midigenesis_ws restore); nothing was created"}, kExitUsage)`
- [ ] T003 [US1] Create tests/workspace_qt/test_ws_cli_import_report.cpp (Qt test, `runCli` as in tests/workspace_qt/test_ws_cli.cpp:39): slot `zipRefusedWithAdvice`: write `a.zip`, `b.mid` and `c.mxl` each starting `PK\x03\x04` (and an empty zip of 22 bytes `PK\x05\x06...`: expect `ws.import.read`, not covered by FR-001, record the result); import each into a new folder: exit 2, stderr has `ws.import.zip` and `unzip it`, the folder does not exist afterwards; make a song with `create`, hash its files, import a zip with `--into` beside it, hash again: equal
- [ ] T004 [US1] Register in tests/workspace_cli.cmake: `mg_add_qtest(mg_qt_tests test_ws_cli_import_report workspace_qt/test_ws_cli_import_report.cpp)`, link `mg_ws_cli`, `add_test(NAME backlog.cap_0222.ac01_unsupported_zip_actionable COMMAND mg_qt_tests test_ws_cli_import_report zipRefusedWithAdvice)` with the TIMEOUT 300 and offscreen ENVIRONMENT of lines 13-15

### Phase 3: User Story 3 - Implausible tempo (P2)

- [ ] T005 [P] [US3] In tests/core_standalone/song_open_check.cpp add slot `tempo_reported`: a file with a tempo meta of 30000 us/quarter (2000 BPM) at tick 960; `openSong`; CHECK one `import.tempo_out_of_range` warning with tick 960 and value `30000 us/quarter (2000 BPM)`, and the song's tempo at tick 960 is 30000 us; register `backlog.cap_0222.ac03_implausible_tempo_reported` in tests/workspace_import.cmake (add to its `set_tests_properties` list)

### Phase 4: User Story 5 - Limit values (P2)

- [ ] T006 [P] [US5] src/export/audio.cpp:60 and src/export/fluidsynth.cpp:339: message "render lasts <endSec rounded up> seconds, limit <maxSeconds> seconds"
- [ ] T007 [P] [US5] src/core/validate.cpp:135: append ", limit <opt.maxEvents> events"
- [ ] T008 [P] [US5] src/export/musicxml_import.cpp:64 "the score is <n> bytes, limit 67108864 bytes"; :191 "the score has more than 2000000 elements, limit 2000000 elements"; :380 "the score has more than <kMaxMeasures> bars, limit <kMaxMeasures> bars"
- [ ] T009 [US5] src/workspace/legacy_import.cpp project branch (line 180): when `readText` fails with `io.too_large`, return `ws.import.read` with "io.too_large: the project file is <file_size> bytes, limit <kMaxProjectFileBytes> bytes"; `readText` (src/core/project.cpp:149) is not changed (pinned by tests/core/util/file_io_check.cpp:324-331)
- [ ] T010 [US5] Add slot `limit_values` to song_open_check.cpp: `audio::renderFrames` with `maxSeconds` 1 on a 4-bar song; `validate` with `maxEvents` 2; a MusicXML text over the bar limit (use the smallest reachable limit; if none is below 1 MB of text, cover :380 only); a project file over the limit via a small `kMaxProjectFileBytes` test seam is not available, so write a file of `kMaxProjectFileBytes + 1` bytes into a ScopedTempDir only if `kMaxProjectFileBytes` is at most 64 MB, else skip with a printed reason; CHECK each message contains both numbers; register `backlog.cap_0222.ac06_limit_messages_give_values`
- [ ] T011 [US5] Grep tests for the old messages ("render exceeds maximum duration", "exceeds limit\"", "larger than 64 MB", "too many elements") and update any exact-match test to the new text

## Part B

### Phase 5: User Story 2 - Report by kind (P1)

- [ ] T012 [US2] src/midi/smf.cpp:888: set `value` of `import.meta_unsupported` to `std::to_string(e.metaType)` (message unchanged)
- [ ] T013 [US2] include/midigenesis/workspace/legacy_import.h: `struct ImportKind { std::string kind; int kept = 0; int folded = 0; int dropped = 0; std::vector<std::pair<int, Tick>> places; };` and `std::vector<ImportKind> kinds;` in `LegacyRead` (read output, never stored)
- [ ] T014 [US2] src/workspace/legacy_import.cpp `readLegacyMidiBytes`: build `kinds` in the data-model order "controller, controller_duplicate, pitch_bend, channel_pressure, poly_pressure, program_change, sysex, meta_<type 0-127>, unmatched_note_off, zero_length_note, dangling_note_on"; kept counts from the song's controls; duplicate = "same channel, tick, controller number and value as the previous controller event of that channel" (kept, folded 0); dropped and places from the per-event warnings `import.sysex_dropped`, `import.meta_unsupported` (by `value`), `import.unmatched_note_off`; places for `zero_length_note` and `dangling_note_on` from their warnings; only kinds with a count > 0
- [ ] T015 [US2] src/cli_ws/ws_cli.cpp `cmdImport` output (after line 1072): text lines `import report: <kind>: kept K, folded F, dropped D` and `  dropped at track N tick T` (N 1-based, at most 20, then `  and M more`) on stderr; `--json` field `import_report` as contracts/cli.md
- [ ] T016 [US2] Add slot `report_kinds` to song_open_check.cpp using `readLegacyMidiBytes`: a file with 2 SysEx, meta types 0x7F and 0x09, 3 pitch bends, a duplicated CC 7, an unmatched note-off and a zero-length note; CHECK one entry per kind with the right counts, `meta_127` and `meta_9` separate, every dropped item has track and tick, and `scoreHash` equals a read of the same bytes taken before building kinds (FR-003: compute the hash from the song before and after `kinds` is filled); register `backlog.cap_0222.ac02_import_report_by_kind`
- [ ] T017 [US2] Add slot `reportPrinted` to tests/workspace_qt/test_ws_cli_import_report.cpp: import the same file through the CLI; stderr has `import report: meta_127: kept 0, folded 0, dropped 1` and a `dropped at track` line; `--json` has `import_report`; register as a second command of `backlog.cap_0222.ac02_import_report_by_kind`? No: register it as `backlog.mg1607.report_printed` (same properties) so the ledger test name stays one core test

## Part C

### Phase 6: User Story 4 - Notation shown (P2)

- [ ] T018 [US4] include/midigenesis/midi/song_open.h: `inline constexpr const char* kNotationInferred = "import.notation_inferred";`; src/midi/song_open.cpp: add it to `isOpenNote` (line 70) and, inside `if (options.estimate)` (line 150), add the note "key <K> (<from the file|estimated from the notes>), meter <N/D> (<from the file|default, the file names none>), spelling <sharps|flats> (from the key)"; key from `song.key` when `keyDeclared` else `analysis::estimateKeyWith(song)`; spelling "0 or more sharps: sharps"; the song's key fields are not changed
- [ ] T019 [US4] Add slot `notation_shown` to song_open_check.cpp: a fixture without key signature in D minor (D F A, A C# E, D) in 3/4; open with the estimate: the note says `key D minor (estimated from the notes)`, `meter 3/4 (from the file)`, `spelling flats (from the key)`, and `song.keyDeclared` is false; the same file without the estimate has no such note; a file with a key signature of 2 sharps shows `key D major (from the file)`; register `backlog.cap_0222.ac05_inferred_notation_shown`

### Phase 7: User Story 6 - Bass for the key (P2)

- [ ] T020 [US6] Add slot `bass_key_weight` to song_open_check.cpp: a file with no bass program and one single-line low track (as the existing `bass_role` slot builds) whose notes stress G while the upper tracks are ambiguous between C and G; open: the track's role is Bass and the `kBassFromRegister` note is present; `analysis::estimateKeyWith(song)` with the role Bass and with the role set to Other on a copy give different results (key or score); register `backlog.cap_0222.ac07_bass_role_by_register`

## Phase 8: Polish

- [ ] T021 docs/cli/README.md: `ws.import.zip`, the import report lines and `import_report`, the notation note, and the reworded limit messages (MG-1607)
- [ ] T022 Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault, confirm its test fails, revert
- [ ] T023 Report per part and per FR; name the studio display split (report and notation note) for the studio window slot

## Dependencies

T001 first. Part A: T002 -> T003 -> T004; T005, T006-T008 parallel; T009 -> T010 -> T011. Part B: T012 -> T013 -> T014 -> T015 -> T016 -> T017. Part C:
T018 -> T019; T020 independent. T021-T023 last. Parts are independent of each other and run in the order A, B, C.

## Strategy

Part A first (smallest, three tests), then B (the largest, about 3 h), then C. Each part ends with its tests green and a commit. Offline; no
provider, no spend; song bytes unchanged; nothing stored.
