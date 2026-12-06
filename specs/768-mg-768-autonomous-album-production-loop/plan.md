# Implementation Plan: Autonomous album production loop

**Branch**: `feat/mg-763-768-auto-cli-mglfix` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/768-mg-768-autonomous-album-production-loop/spec.md`

## Summary

`mg::composer::AutonomousAlbum` (mg_core composer, Qt-free) composes the MG-758 song loop per track and the album
analysis functions. It opens one autonomous session on an album draft branch, splits the album budget per track
(recorded), runs the song loop for each track in plan order, then album checks (MG-703 motif map, MG-759 relations
and seams, MG-695 palette and signature, MG-746 duplicates, MG-765 sequencing percentile), locates each failed check
with the MG-763 album codes to one track or seam, repairs only that track (other tracks locked through the
workspace locks), re-checks every held constraint and rejects a repair that breaks one (`held_broken`). Passes repeat
until satisfied or the album stop rules end the run. One MG-762 decision log per album. The CLI handler
`studio auto album` in src/cli/studio_auto.cpp parses, calls and serialises.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core composer + orchestration (AutonomyLoop, RuleStopPolicy, DecisionLog,
TaxonomyLocator/classifyAlbum, ArchiveSelector), analysis (albumMotifMap, relationsReport, palette/signature checks,
albumDuplicates, album sequencing), workspace (album_store.cpp, locks, branches); mg_studio_cli for the handler

**Storage**: workspace album on a draft branch; decision records

**Testing**: `core.r6_auto_album_loop`, `core.r6_auto_album_locality` (mg_core_tests programs under
tests/r6/autonomy/album/), `cli.r6_auto_album` (CMake script driving midigenesis_ws)

**Target Platform**: Windows x64 | **Project Type**: library + CLI handler + tests

**Performance Goals**: a 4-track mock album under 120 s in Release

**Constraints**: Qt-free core; offline; deterministic; never promotes; seam metrics only re-checked (held-out guards,
never an optimisation target; seam files untouched)

**Scale/Scope**: up to 12 tracks per album; at most 10 album passes (default 3)

## Constitution Check

I toolchain PASS; II offline deterministic PASS; III composes existing engines and checks, no reimplementation PASS;
IV no MIDI writer change PASS; V test-first (three named tests first) PASS; VI honest records (planted faults named,
mechanism result only) PASS; VII no credentials or transcripts PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/composer/autonomous_album.h   (new: AlbumRunOptions, AlbumRun, AutonomousAlbum)
src/composer/autonomous_album.cpp                 (new)
src/cli/studio_auto.cpp                           (edit: `studio auto album` beside the MG-767 group)
src/cli/studio_sources.cmake                      (add the handler)
tests/r6/autonomy/album/auto_album_loop_check.cpp       (core.r6_auto_album_loop)
tests/r6/autonomy/album/auto_album_locality_check.cpp   (core.r6_auto_album_locality)
tests/r6/autonomy/album/auto_album_cli.cmake            (cli.r6_auto_album)
tests/r6/autonomy/album/albums/*.json                   (mock-scripted albums: clean, planted seam, planted duplicate)
tests/core/CMakeLists.txt
```

## Design

Contract: [contracts/auto-album.md](contracts/auto-album.md). Data model: [data-model.md](data-model.md).

1. Budget split: equal shares of each album budget field per track in plan order, remainder to the last; recorded
   as the first decision record (`album_budget`).
2. Pass 0: for each track, `AutonomyLoop::run` on the album draft with the track's plan, the bible (palette,
   motifs) and relation plan in the brief targets; record the track run number.
3. Album check: compute the five reports; the set of satisfied album constraints is `held` after the first check.
4. Locate: `classifyAlbum` over the reports -> ordered album faults (hard first; earliest track). For a seam fault the
   later track of the pair is repaired unless locked (then the earlier; else `lock`).
5. Repair: re-run the song loop for the located track on a new draft branch `auto-album/run-N/<id>/p<pass>` (every
   track has its own draft branch, so no other track can change) with a derived seed (seed + 1000 * pass + track
   index) and its mock script when one is given; re-check all album constraints; if any held constraint fails, keep
   the track's previous branch (revert) and log `held_broken`; if none broke but neither the
   located fault cleared nor the album improved, revert and log `not_better`; else `accepted`. A locked target logs `lock`.
6. Stop: before each pass apply the album rules in order satisfied, budget_*, patience, max_album_passes,
   cancelled.
7. CLI: `studio auto album` (contract) -> `AutonomousAlbum::run` -> envelope; refusals as MG-767.

## Assumptions

- Implementation waits for MG-703, MG-746, MG-759, MG-765 (slot 7 and slot 4) and MG-767 on main.
- "Only the located track changes" is guaranteed by one draft branch per track (implement 2026-12-06, reversible
  lead decision replacing workspace track locks, which do not span branches) and checked by the other tracks' head
  hashes.

## Known issues

- Analyze 2026-12-06 (preamble S6): 0 CRITICAL, 0 HIGH. MEDIUM, handled in implement:
  - FR-006 album records (check results and located fault codes per pass) have no task of their own; T007 and T009
    write them and T006/T008 assert them.
  - FR-010 offline: the CLI test (T012) also runs under `mg_repo_check offline-probe` and requires 0 outbound
    connections, as in MG-767.
  - The seam case "later track locked, earlier repaired" is added to the locality test (T008) beside the `lock` case.
  - held-break.json needs a deterministic planted repair that breaks a held constraint (mock script whose repair plan
    copies a neighbouring track, so the duplicate guard that held fails); designed in T004.
- LOW: the 120 s performance goal is checked by the ctest TIMEOUT (120) of the two core tests, not a separate task.
- Implement 2026-12-06: SC-004 line (core.r6_auto_album_loop, core.r6_auto_album_locality, cli.r6_auto_album) passes
  3/3 on the slot Ninja Release build after merging main; pins update reports no new entry for the album fixtures (only
  a reorder of an existing entry, reverted), so no pins-manifest change.

## Complexity Tracking

None.
