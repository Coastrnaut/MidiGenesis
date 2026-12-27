# Implementation Plan: Concurrent exports never overwrite each other (MG-2114)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The three studio folder exports take a machine-wide per-folder guard (the existing `platform::NamedProcessLock`, named from the
normalized output folder) right after `outFolder` and hold it until the result is returned; a held guard refuses with exit 7
`studio.output.busy`. Without `--overwrite`, their files are placed with the existing `platform::placeNewFile` (rename that never
replaces), so a writer outside the guard is refused rather than overwritten.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core platform layer (NamedProcessLock, placeNewFile), core/paths.h (caseRuleAt, fullPathName),
mg_studio_cli (studio_album_export.cpp, studio_core.cpp); no Qt
**Storage**: export folders only
**Testing**: CTest; in-process Qt-free check program (mg_core_tests), Host and test-only export fault switches as
tests/cli/studio/export/export_take_check.cpp
**Target Platform**: Windows x64 of record (named mutex `Local\<name>`); Linux and macOS (flock in the temp folder)
**Project Type**: CLI (studio commands, also behind MCP and the window's command host)
**Performance Goals**: guard costs one mutex or flock per export
**Constraints**: refusal immediate, no wait; bytes unchanged; offline
**Scale/Scope**: about 80 lines product code, one test program

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I | no new tools | Pass |
| II | platform seam already exists for all three platforms | Pass |
| III | one rule in the shared export path | Pass |
| IV | "exports never overwrite silently"; announced refusal, no silent wait | Pass |
| V | feature test plus the touched export tests | Pass |
| VI | none | Pass |
| VII | none | Pass |

Post-design: pass.

## Design (real code)

1. src/cli/studio/studio_album_export.cpp: add `std::string exportFolderLockName(const fs::path& dir)` = "mg-export-" + the first
   32 hex digits of sha256 of `fullPathName(dir)` with ASCII letters folded when `caseRuleAt(dir)` ignores case (names allow
   only letters, digits, '-' and '_'); declared in src/cli/studio/studio_core.h so the test can name the same guard. Add
   `Result<std::unique_ptr<platform::NamedProcessLock>> holdExportFolder(Invocation&, const fs::path&)`: nullptr under
   `--dry-run`; `acquire(false)` false and not `createFailed()` -> `studio.output.busy` ("another export is writing to this
   folder; nothing was written"); `createFailed()` -> `studio.io.output` ("the export folder could not be guarded; nothing was
   written").
2. Call it right after `outFolder` in `cmdExport` (line 257), `cmdAlbumExport` (1097) and `cmdAlbumExportLanes` (1190); the
   returned guard lives until the handler returns.
3. Exit code: add `studio.output.busy` to the code-to-exit mapping in src/cli/studio/studio_core.cpp so it gives 7 (the table
   already describes 7 as "in use ... busy").
4. src/cli/studio/studio_core.h `OutputSave`: add `bool placeNew = false;`. src/cli/studio/studio_core.cpp `writeOutput`
   (line 381): when `save && save->placeNew && !params["overwrite"].asBool()`, write the bytes to `<target>.mgtmp-<pid>` in the
   same folder, then `platform::placeNewFile(tmp, target)`; `io.exists` -> remove tmp, `studio.output.exists` (exit 7);
   `io.no_exclusive_rename` -> remove tmp and use today's `writeTextAtomic` (the guard still holds the folder; noted in the
   result as `"placed": "replace"`); other errors -> `studio.io.output`. The three commands set `placeNew = true` on every
   `OutputSave` they pass (song file, report, manifest, lane files).
5. Test-only switch `Host::ExportFaults::occupyBeforePlace` (bool): writeOutput writes a stranger file at the target just before
   placing, to prove FR-003. No product caller sets it.
6. Catalog: add exit 7 `studio.output.busy` to the three commands' error lists; regenerate
   tests/resources/generated/reference/cli/command-catalog.md.
7. Test tests/cli/studio/export/export_concurrency_check.cpp (Qt-free, in process): (a) the test holds
   `NamedProcessLock(exportFolderLockName(F))`; each of the three commands into F exits 7 `studio.output.busy` and F's files keep
   their sha256 (with and without `--overwrite`); (b) released: the same command exits 0; (c) guard held on F, export into G
   exits 0; (d) `occupyBeforePlace`: exit 7 `studio.output.exists`, the stranger file unchanged; (e) the folder named
   relatively and absolutely gives one guard name. Planted (in the test only): `wrong-guard-name` holds a guard under the
   un-normalized name and runs `--overwrite`; the export succeeds and replaces the files, and the verdict function used for (a)
   must reject that outcome. Prints `export_concurrency_check: OK`. Registered in tests/core/CMakeLists.txt next to
   export_take_check (line 1171) as `backlog.cap_0499a.ac01_concurrent_exports_do_not_overwrite`, RUN_SERIAL (named
   machine-wide guards), TIMEOUT 300.

### Stored data and goldens
No stored field. No MIDI golden changes. Generated: command-catalog.md.

## Project Structure

```text
src/cli/studio/studio_album_export.cpp; src/cli/studio/studio_core.cpp; src/cli/studio/studio_core.h
tests/cli/studio/export/export_concurrency_check.cpp; tests/core/CMakeLists.txt
tests/resources/generated/reference/cli/command-catalog.md
```

**Structure Decision**: existing layout.

## Complexity Tracking

None. About 2.5 h; no split.
