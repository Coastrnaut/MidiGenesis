# Implementation Plan: A song exported as JSON imports back as the same song

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a source format `score` (LegacyFormat::ScoreJson) read with `compositionFromJson`, chosen by `midigenesis_ws import` when a `.json` file's
top-level `schema` is `midigenesis.composition` (or by `--format score`). An unreadable score JSON is refused with `ws.import.score` (exit 2) and a
hint. Other `.json` files stay MGL plans. Acceptance test `backlog.cap_0325.ac01_import_json_export_back_song`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace, src/core), Qt CLI src/cli_ws | **Storage**: none changed
**Testing**: Qt test in tests/workspace_qt (runCli), registered in tests/workspace_cli.cmake | **Target Platform**: Windows x64, Linux, macOS CI
**Project Type**: desktop app plus CLI | **Performance Goals**: one JSON parse (the sniff reads the file once; the reader parses it again: at most
2 parses of a file up to the project limit) | **Constraints**: offline; studio callers of `legacyFormatForPath` unchanged | **Scale/Scope**: 4 source
files, 1 test file

## Code read

- include/midigenesis/workspace/legacy_import.h:30-34 `LegacyFormat { Project, Midi, Mgl, Journal, SongText, MusicXml }`; `.json` maps to Mgl.
- src/workspace/legacy_import.cpp:102-117 `legacyFormatName` / `legacyFormatFromName` (the loop omits MusicXml; left as is); 76-90 `finish`
  (track ids, title, score hash, envelope); 177-194 the Project branch (sha256 of the bytes, `sourceVersion`); 201-232 the Mgl branch; 285-298
  `importLegacy` commit kind (Mgl -> MglCompile, else ManualEdit; lock change first) and reason "import <format> <file>".
- src/core/score.cpp:276-290 `compositionFromJson`: accepts schema `midigenesis.composition` with `schemaVersion` 1..kSchemaVersion (1), else tries
  `migrateCompositionJson` (v0) and fails.
- src/cli_ws/ws_cli.cpp:1003-1008 format from `--format` or the extension; 559-597 `export --format json` writes `toJson(score).dump()` ("hash = its
  score hash"); 156 `refuse` uses `exitCodeFor` unless a code is given.
- src/cli/studio/studio_core.cpp:261 usage codes -> exit 2.
- Studio callers that rely on `.json` = Mgl: studio_core.cpp:1002, 1121, 1131; studio_lab.cpp:551; studio_analyze_seeds.cpp:44; they are not
  changed (the sniff is in `cmdImport` only).

## Design

1. legacy_import.h: add `ScoreJson` to `LegacyFormat` (name `score`); `bool isScoreJson(const std::string& path);` (reads at most the project file
   limit, parses JSON, true when the top-level `schema` is `midigenesis.composition`; false on any read or parse failure).
2. legacy_import.cpp: `legacyFormatName` case `score`; `legacyFormatFromName` loop includes ScoreJson; `readLegacy` case ScoreJson: `readText(path,
   kMaxProjectFileBytes)`, sha256, `Json::parse` with `projectJsonLimits()`, `compositionFromJson`; on failure return `ws.import.score` "this score
   JSON cannot be read (<reason>); export the song again with this version, or import its .mgproj or .mid file"; `sourceVersion` "schemaVersion N";
   `finish(r, score, path)`. The commit kind falls to ManualEdit and the reason to "import score <file>" through `kindLabel`.
3. ws_cli.cpp `cmdImport`: after line 1005, when `--format` is absent and the format is Mgl and `isScoreJson(path)`, use ScoreJson; the
   unknown-format message lists `score`; usage text line for import names `--format ... score`.
4. studio_core.cpp:261: `ws.import.score` -> kExitUsage.
5. docs/cli/README.md: the `score` source format and the hint.

## Constitution Check

- Single workspace service: the import commits through `importLegacy` as today. PASS. Qt-free core: changes in src/workspace (mg_core) plus the CLI.
  PASS. Stored projects replay unchanged; no stored field. PASS. Offline; no provider or spend; no metric rows. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/legacy_import.h   # ScoreJson, isScoreJson
src/workspace/legacy_import.cpp                 # reader, names
src/cli_ws/ws_cli.cpp                           # sniff, usage and format list
src/cli/studio/studio_core.cpp                  # exit code
tests/workspace_qt/test_ws_cli_score_json.cpp   # new Qt test
tests/workspace_cli.cmake                       # registration
docs/cli/README.md
```

## Complexity Tracking

None. Estimate about 2 h; no split. Shares ws_cli.cpp `cmdImport` with MG-1830, MG-1831 and MG-1607 (merge note: different lines).
