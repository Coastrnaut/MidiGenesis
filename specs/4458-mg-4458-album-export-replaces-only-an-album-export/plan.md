# Implementation Plan: Album export replaces only an album export, and recovers its own leftovers (MG-4458)

**Branch**: `feat/mg-4721-album-export-safe` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Builds on MG-4721 in `ws album export`: one process lock per parent folder for the whole export; a listing of leftover
`<T>.mgold-<16 hex>` / `<T>.mgtmp-<16 hex>` folders that is named in every outcome and never deleted; a put-back of the only
unchanged set-aside copy when T is missing; a test-only pause between the two moves.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (Qt-free); `mg::platform::NamedProcessLock`; MG-4721's `notAnUnchangedExport`
**Storage**: the target folder and its siblings on disk
**Testing**: CTest `workspace.album_cli` (tests/scripts/album_cli_check.cpp), harness `mgh::Session` to hold and kill a child
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: CLI (`midigenesis_ws`)
**Performance Goals**: a busy refusal within 15 s (10 s wait)
**Constraints**: offline; no file outside T and its own run folders is changed; no new platform code
**Scale/Scope**: one function area in src/cli_ws/ws_cli.cpp, one test file

## Constitution Check

- Qt-free core: unchanged (ws_cli is a CLI; mg_core gets no new link). PASS
- C++/CMake tooling only, no new Python. PASS
- Offline default, no providers. PASS
- Data safety (never delete a person's work): the feature only adds naming and a put-back; it deletes nothing. PASS
- Spec Kit workflow with MG id: MG-4458, own folder. PASS (ledger bind requested from the lead; this agent does not write the ledger)

## Project Structure

```text
src/cli_ws/ws_cli.cpp                 # album export: lock, leftovers, put-back, move pause
tests/scripts/album_cli_check.cpp     # ALB-074..077
specs/4458-mg-4458-album-export-replaces-only-an-album-export/
```

## Design

1. At the start of `album export` (after the target is normalised, before the first check): take
   `NamedProcessLock("album-" + first 32 hex of sha256(canonical parent, generic form + "\n" + user))`, polling every 20 ms
   for at most 10 s (as MG-1041's `acquireWithin`); otherwise refuse `ws.cli.busy` (research R1).
2. List leftovers: entries of the parent whose name is `<T name>.mgold-` or `.mgtmp-` plus exactly 16 of `0-9a-f`
   (research R2). Remember them; print one notice and add `leftover_folders` in every outcome, refusals included.
3. If T does not exist and exactly one leftover `.mgold-` exists and `notAnUnchangedExport(it)` is empty: rename it to T,
   drop it from the leftover list, set `restored_folder`, print the put-back notice. A failed rename refuses with the
   existing put-back failure wording naming the folder (research R3).
4. Then MG-4721 runs unchanged; its fresh names are chosen after the listing so they never appear in it.
5. `testPause("MG_TEST_ALBUM_EXPORT_MOVE_GATE")` between setting T aside and moving the new folder in.
6. The lock is released when the command returns.

## Complexity Tracking

None.
