# Implementation Plan: Archive data-only renders and cross-version fixture

**Branch**: `feat/mg-691-album-export-commands` (slot 8 feature group) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/spec.md`

**Predecessors**: MG-645 (R6-003 revision provenance), MG-659 (R6-004 fixture songs), MG-651, MG-652 (pinned
goldens and fixtures); all pass.

## Summary

A portable `.mgarchive` gains, by default, a `renders/` folder: for every branch head of the snapshot, a format 1
Standard MIDI File (`renders/<revision-id>.mid`), a plain JSON note list (`renders/<revision-id>.notes.json`) and one
`renders/index.json`. They are listed in `mgarchive.json` with size and SHA-256 like every other entry and checked on
inspection and import. A database-free reader returns them from the archive file alone. A fixture archive written by
this build from an R6-004 fixture song is committed under `tests/fixtures/r6/archive/`; every later build opens it.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); mg_core stays Qt-free.
**Primary Dependencies**: mg_core workspace (archive, archive_container, backup, store), midi (compositionToSmf,
writeSmf, readSmf), core (Json, score, sha256). The SQLite store adapter (workspace_qt) is only used by the full-build
part of the cross-version test and by the existing Qt archive tests.
**Storage**: the archive container (stored-only ZIP) of MG-353.
**Testing**: `core.r6_archive_data_only` (mg_core_tests, Qt-free, MemoryWorkspaceStore) and
`core.r6_archive_cross_version` (Qt-free container part in every build; the full build adds the SQLite reproduce part).
**Target Platform**: Windows x64 (native MSVC).
**Project Type**: desktop app + CLI; library change in mg_core.
**Performance Goals**: renders add one SMF and one JSON per head (size reported in ArchiveReport.renderBytes).
**Constraints**: offline, no Qt in mg_core, no transcripts in renders, container limit 256 entries (heads capped at 64).
**Scale/Scope**: at most 64 rendered heads per archive.

## Design

1. `include/midigenesis/workspace/archive_renders.h` + `src/workspace/archive_renders.cpp` (new, mg_core):
   - `noteListJson(const Composition&, const std::string& scoreHash, const RevisionId&)`: schema `mg.archive.notes/1`,
     notes taken from the SmfFile the render writes (so the JSON and the MIDI agree by construction: same sort, same V3
     same-key overlap handling, same velocity clamp); `overlap_rewrites` counts the V3 rewrites.
   - `renderHeads(StoreReader&, std::size_t maxHeads = 64) -> Result<ArchiveRenderSet>`: branches with a head (archived
     ones included), heads loaded from the score blob, one render pair per distinct head revision, the index JSON
     (`mg.archive.renders/1`, sorted by branch name, `truncated`, `head_count`).
   - `validArchiveRenderName(name)`: `renders/index.json` or `renders/<rev id>.(mid|notes.json)`.
2. `archive.h/.cpp`: `ArchiveRequest::renders = true`; `ArchiveReport::renderBytes`, `renderedHeads`;
   `ArchiveInspection::renderDirectory`. exportArchive opens the staged backup database read-only with the given
   StoreOpener and renders from that snapshot (same data as the archive), adds the entries, then verifies as today.
   inspectArchive accepts and extracts render entries (to `<scratch>/renders/`), hash-checked.
3. `archive_container.h/.cpp`: `readArchiveRenders(path) -> Result<ArchiveRenders>`: directory, manifest, every
   `renders/` entry read into memory (bounded, CRC and SHA-256 against the manifest); no database is opened. Empty when
   the archive has no renders.
4. `archive_import.cpp`: render names are allowed entries (bounded by the asset size cap); import ignores them.
5. Fixture: `midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into <tmp>/p` then
   `midigenesis_ws studio export --project <tmp>/p --format archive --out <tmp>/out`; the archive is committed as
   `tests/fixtures/r6/archive/v1-main-01.mgarchive` with `expected.json` and `README.md`; `.gitattributes` marks
   `*.mgarchive` binary.
6. Tests: `tests/core/r6_archive/` holds the shared checks (header), the Qt-free program (mg_core_tests
   `r6_archive_check`) and the full-build program (mg_qt_tests `r6_archive_sqlite_check`, links mg_workspace_qt).
   Both named tests run the full-build program when Qt is built (it adds real SQLite exports with renders on and off,
   and the fixture reproduce part), the Qt-free one otherwise.
   The test's independent SMF reader parses header, tracks, VLQ, running status and note on/off itself.

## Constitution Check

- Qt-free core: all new product code is in mg_core workspace; the Qt-linked part is a test program only. PASS
- Offline default: no network, no provider, no process launch. PASS
- Test-first: named tests written before the implementation (tasks). PASS
- Transactional/locks: archives are read-only views of a snapshot; no workspace mutation. PASS
- Fixture hashes: existing goldens unchanged; renders off reproduces the previous layout. PASS
- No attribution, MIT preserved. PASS

## Project Structure

### Documentation (this feature)

```text
specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/archive-renders.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/archive.h, archive_container.h, archive_renders.h (new)
src/workspace/archive.cpp, archive_container.cpp, archive_import.cpp, archive_renders.cpp (new)
tests/core/r6_archive/ (r6_archive_checks.h, r6_archive_check.cpp, r6_archive_sqlite_check.cpp, README.md)
tests/core/CMakeLists.txt (registration)
tests/fixtures/r6/archive/ (v1-main-01.mgarchive, expected.json, README.md)
(the MG-353 contract is not edited; contracts/archive-renders.md of this feature extends it)
```

**Structure Decision**: renders are built in a new archive_renders.cpp (not inside archive.cpp) so the note-list and
render code is shared by export, the database-free reader and the tests; archive_container.cpp hosts the
database-free reader as the prompt asks.

## Assumptions

- A1: Renders come from the staged backup snapshot (consistent with the archived database), not from the live store.
- A2: Note list notes are the notes of the written MIDI (V3 export), so they agree with the SMF exactly; agreement with
  the score is exact except for V3 same-key overlap rewrites, which are counted in `overlap_rewrites` (the test checks
  the score against the SMF with the export report).
- A3: The renders toggle is an API option (default on); no new CLI flag (the studio and `studio export --format
  archive` always write renders).
- A4: Rendered heads are capped at 64 (newest by branch creation when more), keeping the 256-entry container limit.
- A5: The fixture is written once by this build through the product CLI; `expected.json` records counts and hashes.
- A6: Import ignores renders; the database stays the source of truth.

## Known issues

- FR-013 (offline) holds by construction: no network or provider code is touched; no separate test (analyze C3).
- Archives remain non-reproducible byte-for-byte (random archive id, time); the fixture's committed bytes are the
  reference, not a regenerated file.

## Complexity Tracking

None.
