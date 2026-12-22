# Implementation Plan: Album motif analysis across transposition and album order (MG-1415)

**Branch**: `feat/r7-g146-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1415-mg-1415-album-musician-create-cap-0113-part-3/spec.md`

## Summary

A Qt-free mg_core function reads an existing MG-703 album motif map and, per bible motif, lists the adjacent song
pairs of the album order and of one seeded shuffled order with a linked flag (both songs carry a whole use). `studio
album motif-map --order-links` adds it to the result; without the option the output is unchanged. A test plants a
transposed (+5), re-harmonised restatement and proves the map finds it by interval pattern, with planted faults.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (analysis::albumMotifMap, RandomStream), mg_studio_cli

**Storage**: song workspace (read only)

**Testing**: CTest `cli.studio.album_motif_transposed` (album_g146_check mode `motif`, in process, every preset)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: CLI option + core function

**Performance Goals**: no measurable cost over the map (pairs and at most 1,000 shuffles of up to 16 positions)

**Constraints**: offline, deterministic, Qt-free core, advisory, no metric registry row (decision 325), no spend

**Scale/Scope**: one option, one function

## Constitution Check

- II Offline, deterministic Qt-free core: PASS
- III Modular engines: reuses the MG-703 detector; no new matcher: PASS
- V Proportionate verification: one targeted test with two planted faults: PASS
- VI Honest quality: links are descriptions, not quality: PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1415-mg-1415-album-musician-create-cap-0113-part-3/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/album_motif_order_links.h   # new
src/analysis/album/album_motif_order_links.cpp           # new
src/cli/studio/studio_album_motifs.cpp                   # --order-links
tests/cli/studio/album_g146/album_g146_check.cpp         # mode motif
tests/core/CMakeLists.txt                                # cli.studio.album_motif_transposed
tests/governance/gate_core_step/core-step-dropped-tests.tsv
generated: command catalogue, CLI reference, studio.py api block, parity map, interface index
```

**Structure Decision**: a separate file so the MG-703 map source stays untouched.

## Complexity Tracking

None.
