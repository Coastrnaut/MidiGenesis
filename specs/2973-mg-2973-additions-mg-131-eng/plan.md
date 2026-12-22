# Implementation Plan: Audiovisual packages from a batch config, and the alignment refusal tested (MG-2973)

**Branch**: `feat/r7-g090-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

the midigenesis batch command items may carry `"av": true`: after the item's bundle is written, the MG-131 audiovisual package
`<safe name>_av` is exported next to it with the synthetic renderer. The audiovisual options gain a test-only frame
delay so the one-sample alignment refusal and the atomicity of every refusal can be tested.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake 3.25 scripts

**Primary Dependencies**: none new (mg_core export, the synthetic audio renderer)

**Storage**: files in the batch or test folder

**Testing**: QtTest `test_mg2973_av_alignment` (tests/qt, globbed into mg_qt_tests); CTest `cli.mg2973_batch_av`
(cmake -P on the midigenesis batch command)

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: library (mg_core, Qt-free) plus the legacy CLI

**Performance Goals**: a 3-item batch with 2 packages under 120 s

**Constraints**: mg_core stays Qt-free; delay 0 keeps the export byte-identical; items without `av` byte-identical

**Scale/Scope**: about 20 product lines in 3 files, 2 tests

## Constitution Check

- Qt-free core: the change in src/export/visual.cpp uses only core types. PASS
- Offline, no download: synthetic renderer only. PASS
- Determinism and preserved goldens: defaults leave every output unchanged. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/export/visual.h   AvOptions::delayFramesForTest (test hook)
src/export/visual.cpp                 delay applied to the rendered buffer before WAV encode and the alignment check
src/cli/main.cpp                      cmdBatch: item "av": true -> exportAudiovisual(<safe name>_av)
tests/qt/test_mg2973_av_alignment.cpp delay 0/1/2, planted failures, parent listing unchanged
tests/cli/mg2973_batch_av.cmake       batch with and without av; byte compare; refused package exit 6
tests/cli/CMakeLists.txt              cli.mg2973_batch_av registration
```

**Structure Decision**: the hook sits beside the existing failAfterFile hook; the batch change stays in cmdBatch.

## Complexity Tracking

None.
