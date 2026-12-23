# Implementation Plan: Located album findings and order ties (MG-1419)

**Branch**: `feat/r7-g146-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1419-mg-1419-album-musician-measure/spec.md`

## Summary

A Qt-free mg_core builder lists the located findings of an album (palette, reprise, near-duplicate), each naming its
track and seam, by composing three existing checks: the MG-695 palette check, the MG-703 album motif map and the MG-746
near-duplicate guard. It adds no rule or threshold of its own. A new read-only studio command `studio album findings`
prints it. `studio album arc --rank` adds the album order's competition rank and the tie count to a scored report (without the option the MG-702 output is unchanged).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (album::checkAlbumConstraints, analysis::albumMotifMap, analysis::albumDuplicates,
album::arcBaseline); mg_studio_cli (studio command registry, albumcmd helpers)

**Storage**: the song workspace (read only)

**Testing**: CTest `cli.studio.album_finding_located`, `cli.studio.album_arc_identical_tie` (in-process mg_core_tests
driver on a memory workspace, every preset)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: CLI command + core builder

**Performance Goals**: an album of up to 8 tracks in under 30 s (the motif map and guard dominate)

**Constraints**: offline, deterministic, Qt-free core, no provider, no spend, no metric registry row (decision 325),
advisory only (writes nothing)

**Scale/Scope**: one new command, two added arc fields

## Constitution Check

- II Local-first, offline, deterministic core: the builder is in mg_core with no Qt or network. PASS
- III Modular engines: composes existing checks; no new detector. PASS
- V Proportionate verification: two targeted tests with planted faults. PASS
- VI Honest quality: findings are guards, never quality judgements; the reprise is left to the author. PASS
- Studio 2.0 human control: read-only; no reorder or song change. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1419-mg-1419-album-musician-measure/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album_findings.h        # new: AlbumFindings builder
src/composer/album_findings.cpp                      # new
include/midigenesis/composer/album_metrics.h         # ArcBaseline: rank, ties
src/composer/album_metrics.cpp                       # rank and ties in arcBaseline (arcBaselineToJson unchanged)
src/cli/studio/studio_album_findings.cpp             # new: studio album findings
src/cli/studio/studio_album_arc.cpp                  # --rank: rank, ties, tie_statement
src/cli/studio/studio_commands.cpp                   # registration
tests/cli/studio/album_g146/album_g146_check.cpp     # new in-process driver (shared by the G146 ids)
tests/core/CMakeLists.txt                            # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if the core filter drops the tests
generated: docs command-catalog.md, cli-reference.md, studio.py api block (cmake/regen_generated.cmake); interface index
```

**Structure Decision**: core builder beside album_metrics in src/composer (it needs album types), the command beside the
other `studio album` commands.

## Complexity Tracking

None.
