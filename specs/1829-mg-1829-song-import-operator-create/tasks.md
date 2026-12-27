# Tasks: MG-1829 a song exported as JSON imports back as the same song

**CTest regex**: `^backlog\.cap_0325\.ac01_import_json_export_back_song$`
**Area regex**: `^(test_ws_cli|core\.workspace_legacy_import_standalone|backlog\.cap_0220|backlog\.cap_0222|cli\.studio)` plus
`ctest --preset agent-ninja-product` (tests/ and CMake files change).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-cli-ws-import-output` (ledger fail text): skip the sniff in `cmdImport`, so the score JSON is read as a plan -> the round-trip slot fails
  (`ws.import.plan`, no main version).
- `planted-other-hash`: in the ScoreJson branch clear `score.title` before `finish` -> the score-hash and byte-equality checks fail.
- `planted-wrong-exit`: refuse `ws.import.score` without the exit mapping (default exit 3) -> the exit-2 check fails.
- `planted-folder-left`: create the target before reading -> the "no folder" check fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token (`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release`)

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/workspace/legacy_import.h add `ScoreJson` to `enum class LegacyFormat` (line 30), update the name comment (`... | musicxml | score`), and declare `bool isScoreJson(const std::string& path);` with a one-line MG-1829 comment ("true when the file is JSON whose top-level schema is midigenesis.composition")
- [ ] T003 In src/workspace/legacy_import.cpp: `legacyFormatName` case `ScoreJson` -> "score" (line 108); add `LegacyFormat::ScoreJson` to the `legacyFormatFromName` loop (line 114); define `isScoreJson` (readText with `kMaxProjectFileBytes`, `Json::parse` with `projectJsonLimits()`, object with `schema` == "midigenesis.composition"; false on any failure)

## Phase 3: User Story 1 - Round trip (P1)

**Independent test**: export JSON, import, export JSON: same bytes and score hash.

- [ ] T004 [US1] In src/workspace/legacy_import.cpp `readLegacy` add `case LegacyFormat::ScoreJson`: `readText(path, kMaxProjectFileBytes)`, `r.sourceSha256 = sha256Hex(text)`, parse, `compositionFromJson`; `r.sourceVersion = "schemaVersion " + N`; `return finish(std::move(r), score, path)` (title "score title, else the file name without extension")
- [ ] T005 [US1] In src/cli_ws/ws_cli.cpp `cmdImport` after line 1005: when `!a.has("format")`, `*format == LegacyFormat::Mgl` and `isScoreJson(a.positional[0])`, set `format = LegacyFormat::ScoreJson`; add `score` to the `ws.import.format` message (line 1007) and to the import usage line
- [ ] T006 [US1] Create tests/workspace_qt/test_ws_cli_score_json.cpp (Qt test, `runCli` as tests/workspace_qt/test_ws_cli.cpp:39) slot `exportedJsonImportsBack`: `create` a song, add notes with `command --request` (as test_ws_cli.cpp does), `export --format json --out a.json`, `import a.json --into B --json`: exit 0, `migration.from_format` == "score", `main.score_hash` equals the source version's score hash (read with `info --json`); `export B --format json --out b.json`: bytes of a.json == b.json; an MGL plan saved as `plan.json` still imports with `from_format` "mgl"; a copy of a.json named `a.txt` imported with `--format score` gives the same score hash (FR-002); a song with a locked track exported and imported keeps the lock (`info --json` shows it)
- [ ] T007 [US1] Register in tests/workspace_cli.cmake: `mg_add_qtest(mg_qt_tests test_ws_cli_score_json workspace_qt/test_ws_cli_score_json.cpp)`, link `mg_ws_cli`, `add_test(NAME backlog.cap_0325.ac01_import_json_export_back_song COMMAND mg_qt_tests test_ws_cli_score_json exportedJsonImportsBack)` with TIMEOUT 300 and the offscreen ENVIRONMENT of lines 13-15

## Phase 4: User Story 2 - Hint (P1)

**Independent test**: a score JSON with `schemaVersion` 99 and one with a broken track give exit 2 and the hint.

- [ ] T008 [US2] In the ScoreJson branch (T004) map a parse or `compositionFromJson` failure to `ws.import.score` with "this score JSON cannot be read (<reason>); export the song again with this version, or import its .mgproj or .mid file"
- [ ] T009 [US2] In src/cli/studio/studio_core.cpp:261 add `ws.import.score` to the codes that return `kExitUsage`
- [ ] T010 [US2] Extend the Qt test with slot logic in `exportedJsonImportsBack` (same registered test): edit a.json to `"schemaVersion": 99` and import into C: exit 2, stderr has `ws.import.score` and `export the song again`, C does not exist; a.json with a track whose notes is a string: same

## Phase 5: Polish

- [ ] T011 [P] docs/cli/README.md: the `score` source format of `midigenesis_ws import`, its detection and `ws.import.score` (MG-1829)
- [ ] T012 Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault, confirm the test fails, revert
- [ ] T013 Report; note the shared `cmdImport` lines with MG-1607, MG-1830 and MG-1831

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T012 -> T013; T011 any time after T005.

## Strategy

MVP is US1. About 2 h; no split. Offline, temporary folders only; no provider, no spend; stored projects unchanged.
