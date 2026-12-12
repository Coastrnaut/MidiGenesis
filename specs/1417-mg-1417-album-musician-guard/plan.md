# Implementation Plan: Undeclared cross-track links in the album check

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1417-mg-1417-album-musician-guard/spec.md`

## Summary

Add an album link measurement to the MG-695/MG-630 album code in `src/composer/album_metrics.cpp`: six-note figures
(five intervals) of the same melodic search lines the motif search reads, collected per produced song, compared by
intervals, split into declared (contained in or containing a form of a declared bible motif) and undeclared, and
counted as links when found in two or more songs. The result (`AlbumLinks`) and its JSON (`albumLinksToJson`) are
new; nothing existing changes. The `studio album check` wiring (a `links` section beside `palette` and `order`), its
catalog schema and the CLI test are requested from the CLI lane. One core test is written and compiled, not run.

## Technical Context

**Language/Version**: C++20 (the project toolchains: MSVC of record, AppleClang and GCC/Clang for the platform builds)

**Primary Dependencies**: `mg_core` only (album types, MGL motif resolution, `Json`); no Qt, no network

**Storage**: N/A (reads the album and its song versions given by the caller)

**Testing**: one `mg_core_tests` program `album_links_check` (tests/album/checks), CTest `core.album_links_undeclared`
in `tests/composer.cmake`; written and compiled, not run (owner 2026-12-12)

**Target Platform**: every preset, including the Qt-free core presets

**Project Type**: library function in the Qt-free core

**Performance Goals**: one pass over each search line plus a sorted figure table: O(total notes x log)

**Constraints**: deterministic output bytes; existing outputs (MG-695 checks, MG-630 metrics, autonomous album items)
byte-identical; exact counts (SC-005)

**Scale/Scope**: albums the album store accepts (tens of songs)

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: plain C++ in mg_core; builds on every preset |
| II. Local-first, deterministic core | Pass: no provider, network, clock or randomness; ordered containers only |
| III. Modular engines | Pass: a new function beside the MG-695 checks; callers opt in |
| IV. MIDI correctness | Pass: reads notes only; writes nothing |
| V. Test-first, evidence-backed | Deviation by owner direction: the test is written and compiled first, and runs in the owner's final test run (recorded as "written, not run") |
| VI. Honest quality claims | Pass: a descriptor, explicitly "not a judgement"; no pass/fail item |
| VII. Provenance and license | Pass: no external data |

No unjustified violation. Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/1417-mg-1417-album-musician-guard/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/album-links.md
├── checklists/requirements.md
└── tasks.md            (from /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/composer/album_metrics.h   AlbumLinks, LinkFigure, albumLinks(), albumLinksToJson()
src/composer/album_metrics.cpp                 the measurement
tests/album/checks/album_links_check.cpp       core test (constructed albums, planted failure)
tests/composer.cmake                           registers core.album_links_undeclared
```

**Structure Decision**: extend the existing album metrics unit; it already owns the search lines and the declared
motif forms (`formsOf`), so the figure rules share one definition with the MG-695 motif search.

## Requests to other lanes

- CLI lane: in `src/cli/studio/studio_album_export.cpp` `cmdAlbumCheck`, add `j["links"] = album::albumLinksToJson(...)`
  from the same song versions (`inputs[i].score`), add `links` to the command's output schema (not required, so old
  readers keep working), and add `cli.studio.album_check_undeclared_links` (tests/cli) on a project whose two songs
  share an undeclared figure: `links.undeclared >= 1`, `outcome` unchanged.
- Lead: test-audit and dispositions rows for `core.album_links_undeclared`.

## Complexity Tracking

None.
