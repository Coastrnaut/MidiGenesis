# Implementation Plan: An interrupted export never leaves half a file (MG-3922)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Split of**: MG-2119 part c ([plan §c](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/plan.md))

## Summary

A new in-process check, `atomic_export_check`, runs `studio export --format mid|musicxml --overwrite` over files of an earlier version
with the test-only switch `Host::exportFaults.outputSave` set to each of Create, Write, Flush, Replace and FolderFlush, and once with
no fault. Registered as `backlog.cap_0502.ac04_atomic_export`. The grep of FR-005 found one export write that bypasses the atomic
writer: the part clip writer (`writeAll` in src/export/part_clip.cpp, MG-3482). It moves onto `midi::writeFileAtomic`, same bytes.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_studio_cli and mg_core (as export_take_check); no Qt
**Testing**: mg_core_tests program `atomic_export_check` with the MG-3524 helpers pattern (in-memory store, `st::run`)
**Constraints**: offline; exports that do not fail keep their bytes; nothing is killed
**Scale/Scope**: one test file (~200 lines), registration, one tsv row, a 3-line change in part_clip.cpp

## Constitution Check

- Qt-free: mg_studio_cli and mg_core only. Pass.
- No provider, no spend. Pass.
- Planted fault `partial-write`. Pass.
- Byte identity: the part clip files keep their bytes (only how they are saved changes). Pass.

## Project Structure

```text
tests/cli/studio/export/atomic_export_check.cpp   # new
tests/core/CMakeLists.txt                         # registration beside export_take_check
tests/governance/gate_core_step/core-step-dropped-tests.tsv
src/export/part_clip.cpp                          # writeAll -> midi::writeFileAtomic
```

## Grep result (FR-005)

`std::ofstream` or `fopen` in src/export and src/cli/studio:
- src/export/part_clip.cpp `writeAll` (part clip MIDI and WAV): an export write, moved onto the atomic writer here.
- src/cli/studio/studio_listen.cpp, studio_metric_cards.cpp, studio_stats_validate.cpp, studio_theory_fixtures.cpp: listening sets,
  metric cards, statistics and fixture tools, not song exports; out of scope and left as they are.

## Found at implement: the fault switch skipped the writer

`Invocation::writeOutput` (src/cli/studio/studio_core.cpp) failed *instead of* writing when `OutputSave::failAt` was Create, Write,
Flush or Replace, so a fault never made or removed a temporary file and the check would pass trivially. It now passes the step to
`platform::saveAtomic` (`SaveOptions::failAt`), so the real writer fails at that step. The no-fault path is unchanged
(`writeTextAtomic`), and the codes stay `studio.io.output`; FolderFlush still replaces the file and warns `studio.io.folder_flush`.
