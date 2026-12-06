# Implementation Plan: Album, export, analyze and metrics commands on workspace revisions

**Branch**: `feat/mg-691-album-export-commands` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/691-mg-691-album-export-analyze-and-metrics-commands-on-wor/spec.md`
(MG-691, R6-069; prompts docs/lab/round6/prompts.md#r6-069).

## Summary

Eight studio commands in one Qt-free handler file `src/cli/studio_album_export.cpp` (collected by the
`studio_*.cpp` glob, registered through `addAlbumExportCommands` from `addBuiltinCommands`):

- `studio export --format mid|musicxml|mgproj|archive|package [--revision T | --branch B] --out DIR` calls exactly the
  mg_core functions the studio calls (`midi::writeSmf(midi::compositionToSmf(c))`, `exporter::toMusicXml(c).xml`,
  `projectText(c)`, `exporter::exportBundle(c, nullptr, DIR, "song", BundleOptions{})`, `ws::exportArchive(store,
  request, opener)`) on the score of `WorkspaceService::snapshotAt(T)` (or the branch head) and writes
  `song.<format>.manifest.json` (`mg.studio.export_manifest/1`).
- `studio analyze [--all] [--seeds LIST] [--mgl FILE]` and `studio metrics [--seeds LIST]` read only
  `analysis::registryReport` (one engine, MG-667) and, for seeds, `analysis::seedVariance` with a realiser that compiles
  the revision's attached plan with `mgl::compile` per listed seed.
- `studio album create|add-track|order|check|export` call `ws::AlbumService` and the `album::` functions
  (`sequenceAlbum`, `applySequence`, `checkArc`, `exportBundle`) exactly as `midigenesis_ws album` does; `check` adds a
  palette result computed from the produced songs' track programs and the bible palette.

The host interface gains one trailing member, `Host::storeOpener` (a `ws::StoreOpener`, empty on the Qt-free host),
set by `src/cli_ws/studio_host.cpp` to `ws::sqliteStoreOpener()` so the archive can snapshot the persistent store.
`run()` forwards the new options (`--all`, `--apply` flags; `--seeds`, `--mgl`, `--file`, `--title`, `--keys`, `--id`,
`--slot`, `--album-base`, `--album-revision`, `--reason`) in one MG-691 line, and `--mgl FILE` opens the song like
`--spec` when no `--project`/`--input` is given.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX; `if constexpr` for every constant condition), CMake presets; tests in C++
(mg_core_tests runner) and `cmake -P` (no Python).

**Primary Dependencies**: mg_core (workspace service + album store + archive, composer album, export package,
analysis registry report, mgl compile); mg_studio_cli; the SQLite store opener only in `midigenesis_ws` (Qt layer).

**Predecessors**: MG-662 (R6-061 command table, envelope, exit codes), MG-667 (R6-005 registry report engine and
seed variance), MG-659 (R6-004 frozen fixture songs), MG-651/MG-652 (golden and per-area test rules); existing album
store MG-629, album metrics MG-630, portable archive MG-353, production bundle MG-103.

**Storage**: the workspace store (album revisions only); exports to the `--out` folder.

**Testing**: `core.r6_studio_album` and `core.r6_studio_export_manifest` (one Qt-free program
`tests/cli/studio/album_export/studio_album_export_check.cpp`, in-process `studio::run` with a test host that keeps a
`MemoryWorkspaceStore` across calls), `cli.r6_studio_analyze` (`cmake -P` script driving `midigenesis_ws` on a
temporary project directory and `midigenesis_studio_core` on the same MGL file).

**Target Platform**: Windows x64 native.

**Project Type**: CLI command family over a library.

**Performance Goals**: each command on a fixture song well under 10 s (package renders the oscillator preview).

**Constraints**: offline, 0 USD, deterministic manifests (no time, no path), no new exit code, outputs only under
`--out` outside the project, album writes only through the album store as the person.

**Scale/Scope**: album up to 16 tracks; seeds up to 100.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | MSVC + CMake presets; Release Ninja build in the slot. PASS |
| II Offline, deterministic core | No provider/network; mg_core untouched except none; the library stays Qt-free (the SQLite opener is injected by the Qt host). PASS |
| III Modular engines, safe integrations | Wraps existing service/album/export/registry APIs; single Song Workspace Service, no second mutable score. PASS |
| IV Verified MIDI correctness | Same MIDI writer as the studio; byte identity tested. PASS |
| V Test-first, evidence | Three named tests written before the handlers; transcript and manifests under `.autonomy/evidence/MG-691/`. PASS |
| VI Honest quality claims | Every metric output states `diagnostic, not quality`; unknown = null. PASS |
| VII Provenance, privacy, MIT | Fixtures are the frozen R6-004 songs; manifests and results carry file names and hashes only. PASS |

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/691-mg-691-album-export-analyze-and-metrics-commands-on-wor/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-export-analyze.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio_album_export.cpp      # NEW: 8 handlers + catalog records + addAlbumExportCommands
src/cli/studio_core.h                # + Host::storeOpener, Invocation::store/host (trailing), addAlbumExportCommands
src/cli/studio_core.cpp              # one MG-691 option-forwarding block, flags all/apply, --mgl opens the song
src/cli/studio_commands.cpp          # + addAlbumExportCommands(r)
src/cli_ws/studio_host.cpp           # + h.storeOpener = ws::sqliteStoreOpener()
tests/cli/studio/album_export/       # NEW: studio_album_export_check.cpp, r6_studio_analyze.cmake, album fixture
tests/core/CMakeLists.txt            # + core.r6_studio_album, core.r6_studio_export_manifest
tests/cli/CMakeLists.txt             # + cli.r6_studio_analyze
docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md   # contract (copy of the spec contract)
docs/cli/README.md                   # command groups line
docs/lab/reference/cli/command-catalog.md   # regenerated
```

**Structure Decision**: one handler file as the R6-069 proposal names (`src/cli/studio_album_export.cpp`); no mg_core
change, so the palette check lives in the handler file (a descriptor over existing album data, not a new metric).

## Complexity Tracking

None.
