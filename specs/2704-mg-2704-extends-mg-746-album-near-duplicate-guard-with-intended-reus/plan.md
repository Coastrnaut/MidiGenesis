# Implementation Plan: Album near-duplicate guard controls (MG-2704, extends MG-746)

**Branch**: `feat/r7-g145-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/spec.md`

## Summary

Add an opt-in, read-only controls section to `studio album duplicates` (`--controls`, schema
`mg.album.duplicates.controls/1`): palette rows per pair, a within-collection baseline with flag margins, robustness
probes (transpose +5, time scale x2, mode change) run through the unchanged MG-746 guard with a miss rate per kind, and
mask specificity (removed == inside declared uses, plus an unrelated-copy control). One new Qt-free core unit computes
the controls by calling `albumDuplicates` and `maskMotifOccurrences` and the MG-703 motif map only; the CLI adds the flag.
Without the flag the output is byte-identical to MG-746.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux and macOS CI)

**Primary Dependencies**: mg_core analysis library (MG-746 guard, MG-703 album motif map, MG-743 representations); no Qt in core

**Storage**: none (reads the workspace album revision through the existing album store; writes nothing)

**Testing**: CTest: `core.album_dup_controls` (check program in mg_core_tests), `cli.album_dup_controls` (cmake -P over the real `midigenesis_ws`)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: library + CLI

**Performance Goals**: four-song fixture album with controls under 60 s (SC-005); 3 probes per song = 3N extra two-song guard runs

**Constraints**: offline, deterministic, no provider call, no metric registry row (decision 325), no new sequence-matching code

**Scale/Scope**: albums of a few to ~20 songs

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, offline, deterministic core: core unit Qt-free and deterministic (fixed transforms, no chance draws). PASS
- III Modular engines: reuses the MG-746 guard, adds no detector. PASS
- IV Verified MIDI correctness: transforms clamp pitch to 0..127 and keep ticks non-negative. PASS
- V Proportionate verification: one core check with planted faults, one CLI test on the real binary. PASS
- VI Honest quality claims: report states the controls are advice about this guard on this album, not quality or originality. PASS
- VII Provenance and privacy: no data leaves the machine; no songs changed. PASS
- Studio 2.0 human control: read-only, never reorders or edits songs. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/album-duplicate-controls.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/album_duplicate_controls.h   # new: report types, probe transforms, entry point, JSON
src/analysis/album/album_duplicate_controls.cpp           # new: Qt-free implementation
src/CMakeLists.txt (or the analysis source list)           # add the new .cpp to mg_core
src/cli/studio/studio_album_duplicates.cpp                 # --controls flag, params/output schema
tests/r6/autonomy/album_duplicates/album_dup_controls_check.cpp   # new core check
tests/r6/autonomy/album_duplicates/album_dup_controls.cmake       # new CLI test
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt        # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv # if the new test is dropped by the core filter
tests/resources/generated/reference/... (interface index, CLI reference goldens)  # regenerated for the new param
```

**Structure Decision**: single project; the controls live beside the MG-746 guard in `src/analysis/album/`.

## Complexity Tracking

None.
