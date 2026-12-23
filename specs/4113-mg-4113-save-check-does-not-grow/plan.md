# Implementation Plan: A save's check does not grow with the song's history (MG-4113)

**Branch**: `fix/recheck-studio-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4113-mg-4113-save-check-does-not-grow/spec.md`; built with MG-4049
(`specs/4049-mg-4049-studio-damaged-song-guard`).

## Summary

The write path of `midigenesis_ws studio` (src/cli_ws/studio_host.cpp:172, `openStudioProject`) replaces the
whole-history integrity report with a write check: a Qt-free function in mg_core that reads, for every branch, the
current version's record, its envelope and each object the envelope names, through the store's verified blob reads, and
reports the problems found and the number of objects read. Problems feed the existing health guard
(`HealthGuardedStore::setIntegrity` + `recheck`), so a damaged current version refuses the write with `ws.health.corrupt`
before anything is stored. Objects a write uses beyond the current versions are already verified when read
(`SqlBlobStore::get`) or reused (`SqlBlobStore::put` re-hashes the stored copy), so AC-3 holds without a second pass.
The whole-history report stays where it is: `midigenesis_ws health` (ws_cli.cpp:921), backup (backup.cpp:143), restore,
and the studio's opening (MG-4049, document.cpp `checkSongFile`).

## Technical Context

**Language/Version**: C++20 (MSVC 2022, GCC/Clang presets)
**Primary Dependencies**: mg_core workspace layer (store, service, envelope, health); mg_ws_cli host; Qt only in the
SQLite store and the tests
**Storage**: the song's SQLite workspace file (unchanged schema)
**Testing**: QtTest program in tests/workspace_qt calling `mg::wscli::run` in-process (the `midigenesis_ws` command line)
**Target Platform**: Windows x64 (record), Linux, macOS (development)
**Project Type**: desktop studio + command line
**Performance Goals**: write-check objects read after 200 versions <= 1.2 x after 1 version (counted, not timed)
**Constraints**: mg_core stays Qt-free; no schema change; no new field in the studio envelope; no provider call
**Scale/Scope**: one function (header + source), one call site, one test program with 3 slots

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first deterministic core: the check is in mg_core, Qt-free, reads only. Pass.
- III Modular engines: no engine change. Pass.
- IV MIDI correctness: no MIDI change. Pass.
- V Proportionate, honest verification: counted measure, person's-way tests, one planted fault. Pass.
- VI Honest quality claims: the count is reported, not timed; the narrowed scope is stated (old versions are found at
  opening, health and backup). Pass.
- VII Provenance/privacy: no data leaves the machine. Pass.
- Studio 2.0 durability: a damaged current version refuses the write before anything is stored; a refused write
  changes no byte. Pass.

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/4113-mg-4113-save-check-does-not-grow/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/write-check.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/health.h     # WriteScopeReport, checkWriteScope (Qt-free)
src/workspace/health.cpp                    # checkWriteScope
src/cli_ws/studio_host.cpp                  # write path: checkWriteScope in place of integrityProblems
tests/workspace_qt/test_mg4113_save_check.cpp   # the person's way (midigenesis_ws studio / health)
tests/workspace_qt/CMakeLists.txt           # registers backlog.mg4113.ac01..ac03
```

**Structure Decision**: the check sits beside the health guard it feeds (health.h), so the studio command line and any
later host use one function; the studio window keeps MG-4049's whole-history check at its opening.

## Complexity Tracking

None.
