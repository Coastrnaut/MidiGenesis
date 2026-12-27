# Implementation Plan: Refuse a header-only plan on import

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MGL reader records whether the compile reported `mgl.compile.no_sections` (a new `LegacyRead::planHasNoSections`). `midigenesis_ws import`
refuses such a read with `ws.import.plan` (exit 5) right after reading, before the target folder is created. Studio `--input` and every other
reader caller ignore the flag. Acceptance test `backlog.cap_0326.ac01_refuse_header_only_plan`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace, src/mgl), Qt CLI src/cli_ws | **Storage**: none (the flag is
in memory only) | **Testing**: Qt test in tests/workspace_qt (runCli), registered in tests/workspace_cli.cmake | **Target Platform**: Windows
x64, Linux, macOS CI | **Project Type**: desktop app plus CLI | **Performance Goals**: no extra parse | **Constraints**: offline; studio
callers unchanged | **Scale/Scope**: 3 source files, 1 test file

## Code read

- src/mgl/compiler.cpp:577-578: `if (doc.sections.empty()) note(ds, "mgl.compile.no_sections", ...)`; severity Note (compiler.cpp:48), so the
  compile succeeds.
- src/workspace/legacy_import.cpp:201-231 Mgl branch: `planError` keeps only Error-severity diagnostics; the warnings loop (223-224) keeps
  Warning and `kVoicingHeardCode`; the note is dropped today.
- include/midigenesis/workspace/legacy_import.h:41-52 `LegacyRead` (format, fileName, sha, title, sourceVersion, envelope, scoreHash, dropped,
  warnings, familyCounts).
- src/cli_ws/ws_cli.cpp:1027-1041 reads every source "before the target is touched"; 1042 creates the folder; 1059 `importLegacy`.
- src/cli/studio/studio_core.cpp:1129-1140 studio `--input` reads and imports into a memory store: unchanged (FR scope, Clarifications).
- src/cli/studio/studio_core.cpp:245-265 `exitCodeFor`: `ws.import.plan` -> 5 already.

## Design

1. legacy_import.h: `bool planHasNoSections = false;  // MG-1830: the plan compiled with mgl.compile.no_sections (MGL only)`.
2. legacy_import.cpp Mgl branch, after the compile: set `r.planHasNoSections` when any compiled diagnostic has code `mgl.compile.no_sections`.
3. ws_cli.cpp after the primary read (line 1033): `if (primary->planHasNoSections) return refuse(c, {"ws.import.plan", "the plan has no
   sections and was not imported (mgl.compile.no_sections): add at least one SECTION line"});` (exit 5 through `exitCodeFor`).
4. docs/cli/README.md: the refusal under `midigenesis_ws import`.

## Constitution Check

- One workspace service: no commit is made on refusal. PASS. Qt-free core: the flag is in src/workspace. PASS. Stored projects replay
  unchanged; no stored field. PASS. Offline; no provider, spend or metric rows. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/legacy_import.h
src/workspace/legacy_import.cpp
src/cli_ws/ws_cli.cpp
tests/workspace_qt/test_ws_cli_header_only.cpp
tests/workspace_cli.cmake
docs/cli/README.md
```

## Complexity Tracking

None. About 1 h; no split. Shares `cmdImport` and the Mgl branch with MG-1829, MG-1831 and MG-1607 (merge note, different lines).
Risk: an existing test that imports a header-only plan through `midigenesis_ws import` would now fail; T001 searches for one.
