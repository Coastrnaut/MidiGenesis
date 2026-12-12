# Implementation Plan: Undeclared cross-track links in the album check

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1417-mg-1417-album-musician-guard/spec.md`

## Summary

Amended 2026-12-12 (lead decision 17:58): `album::albumLinks` in `src/composer/album_metrics.cpp` calls the MG-1234
measurement (`mg::analysis::albumLinks`, one draw: only its figures, link count and places are read) on the album's
produced songs with the bible motifs as declared motifs, and adds the undeclared figures with their songs, the linked
song pairs and the MG-630 declared-motif recurrence count. The result (`AlbumLinks`) and its JSON (`albumLinksToJson`) are
new; nothing existing changes. The `studio album check` wiring (a `links` section beside `palette` and `order`), its
catalog schema and the CLI test are requested from the CLI lane. One core test is written and compiled, not run.

## Technical Context

**Language/Version**: C++20 (the project toolchains: MSVC of record, AppleClang and GCC/Clang for the platform builds)

**Primary Dependencies**: `mg_core` only (album types, MGL motif resolution, MG-1234 `analysis::albumLinks`, `Json`); no Qt, no network

**Storage**: N/A (reads the album and its song versions given by the caller)

**Testing**: one `mg_core_tests` program `album_undeclared_links_check` (tests/album/checks), CTest `core.album_links_undeclared`
in `tests/composer.cmake`; written and compiled, not run (owner 2026-12-12)

**Target Platform**: every preset, including the Qt-free core presets

**Project Type**: library function in the Qt-free core

**Performance Goals**: MG-1234 with one chance draw (two passes over the voice lines) plus the MG-630 motif search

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
tests/album/checks/album_undeclared_links_check.cpp       core test (constructed albums, planted failure)
tests/composer.cmake                           registers core.album_links_undeclared
```

**Structure Decision**: extend the existing album metrics unit, which owns the declared-motif recurrence, and take the
figures from MG-1234 so `studio album links` and `studio album check` agree.

## Requests to other lanes

- CLI lane: in `src/cli/studio/studio_album_export.cpp` `cmdAlbumCheck`, add `j["links"] = album::albumLinksToJson(...)`
  from the same song versions (`inputs[i].score`), add `links` to the command's output schema (not required, so old
  readers keep working), and add `cli.studio.album_check_undeclared_links` (tests/cli) on a project whose two songs
  share an undeclared figure: `links.undeclared >= 1`, `outcome` unchanged.
- Lead: test-audit and dispositions rows for `core.album_links_undeclared`.

## Complexity Tracking

None.
