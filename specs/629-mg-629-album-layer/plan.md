# Implementation Plan: Album layer

**Branch**: `feat/mg-629-album-layer` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/629-mg-629-album-layer/spec.md`

## Summary

Add a Qt-free album model (`mg::album`: strict `mg.album/1` schema, canonical JSON, bible, tracks with arc slots),
per-track readings (bar-weighted plan ENERGY, notes per second, mean velocity, combined energy), the `classic-v1` arc
template check with an energy margin, deterministic sequencing (fewest violations, then key flow, then input order),
and an export bundle (per-track .mid/.mgl bytes plus `manifest.json`). Persist album revisions through the song
workspace (`mg::ws::AlbumService` over `WorkspaceService` and its store write transaction: stale refusal, person-only
changes, append-only `album.committed` events, track song version and album revision in one transaction). Expose
`midigenesis_ws album show|set|add-track|sequence|check|history|export`.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 for the process test
**Primary Dependencies**: mg_core only (core JSON, SHA-256, score, MGL parser/formatter, SMF writer, workspace
service/store); the CLI uses the existing SQLite adapter (`mg_workspace_qt`)
**Storage**: existing workspace store; album revisions are events of kind `album.committed` with subject = workspace
id and the canonical album in the payload (<= 16 KiB event bound; album canonical bytes capped at 12 KiB). No schema
migration, no new blob kind.
**Testing**: Qt-free `core.album` check (every preset incl. core-only); `workspace.album_cli` Python process test
over the real `midigenesis_ws` and SQLite store with the 4-track fixture.
**Target Platform**: Windows x64
**Project Type**: native desktop application + CLI
**Performance Goals**: exhaustive sequencing of 8 tracks (40320 orders) < 1 s
**Constraints**: no Qt/network in mg_core; offline; export only to a person-chosen folder outside the workspace
**Scale/Scope**: one album per workspace, 1..16 tracks

## Constitution Check

- I Native toolchain: MSVC/CMake only. PASS.
- II Local-first deterministic core: all logic in mg_core, offline, deterministic order and canonical bytes. PASS.
- III Modular/safe integrations: no provider code; nothing contacts a model. PASS.
- IV MIDI correctness: export uses the existing `compositionToSmf`/`writeSmf`; the test reads every exported file back
  and compares note counts. PASS.
- V Test-first: `core.album` and `workspace.album_cli` written first; red-phase log in
  `.autonomy/evidence/MG-629/red-phase.log`. PASS (planned). Required evidence under `.autonomy/evidence/MG-629/`:
  `red-phase.log`; `configure.log` and `build-release.log` (Release build); `ctest-release-targeted.log`
  (`core.album`, `workspace.album_cli`); `ctest-release-regression.log` (workspace, CLI, core standalone, governance
  and docs tests); `core-configure.log`, `core-build-release.log` and `ctest-core-release.log` (Qt-free core-only
  build and `core.*` tests); and a `README.md` naming the source revision and each log's result.
- VI Honest quality: readings and the arc check are guards, not quality judgements; nothing claims listening. PASS.
- VII Provenance: the 4 fixture plans are the research lab's own original P0 MGL (project material, MIT), copied
  into `tests/fixtures/album/` with provenance in research.md; no copied music. PASS.
- Studio 2.0 durability and human control: album changes only through the workspace write transaction with stale
  refusal; assistant callers refused; export never automatic. PASS.

## Divergence notes

- Predecessor MG-628 is not recorded; MG-629 touches none of its files.
- Album records live in the event table instead of a dedicated table so no schema migration (and no change to the
  pinned schema files) is needed; a later migration may move them without changing `mg.album/1`.

## Design

- `include/midigenesis/composer/album.h`, `src/composer/album.cpp` (namespace `mg::album`): model, validation, JSON,
  key parsing and key flow, readings, arc check, sequencing, slots, export bundle. Contract:
  [contracts/album-core.md](contracts/album-core.md).
- `include/midigenesis/workspace/album_store.h`, `src/workspace/album_store.cpp` (namespace `mg::ws`): `AlbumService`.
  Thread/transaction boundary: every change is one `WorkspaceStore::write()` transaction (or the MG-561
  `alsoInTransaction` hook of a song commit for add-track) in which the album head is re-read and compared with the
  base token; readers use one `read()` snapshot. Not internally synchronized beyond the store (as WorkspaceService).
- `src/cli_ws/ws_cli.cpp`: `album` command group (contract [contracts/album-cli.md](contracts/album-cli.md)); write
  subcommands take the project lock like other write commands; export writes files only with `--out`, refuses an
  existing folder without `--overwrite` and any folder inside the workspace directory, writes into a temporary sibling
  folder and renames it into place.
- Tests: `tests/core_standalone/album_check.cpp` (`core.album`), `tests/scripts/album_cli_check.py`
  (`workspace.album_cli`, RUN_SERIAL), fixtures `tests/fixtures/album/*.mgl` and `album.json`.

## Project Structure

### Documentation (this feature)

```text
specs/629-mg-629-album-layer/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/album-core.md
├── contracts/album-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album.h        (new)
include/midigenesis/workspace/album_store.h (new)
src/composer/album.cpp                      (new)
src/workspace/album_store.cpp               (new)
src/cli_ws/ws_cli.cpp                       (album command group)
tests/core_standalone/album_check.cpp       (new)
tests/scripts/album_cli_check.py            (new)
tests/fixtures/album/                       (new)
tests/CMakeLists.txt, tests/workspace_cli.cmake (test registration)
docs/guides/workspace-cli.md                (album section)
```

**Structure Decision**: model in `composer` (song-level composition objects such as briefs live there), persistence
next to the other workspace records, CLI in the existing workspace command line.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Album records in the event table | no schema migration in a shared, pinned schema | a new table needs a migration in both stores and touches pinned files other features also extend |
