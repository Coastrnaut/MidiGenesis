# Implementation Plan: mg_core part 2 portable for GCC and Clang, and cross-platform note identity

**Branch**: `feat/mg-983-985-linux-build` (group L1) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

1. Part 2 mode of the MG-984 check program `tests/core_standalone/r7_linux_build_check.cpp` (already parses `part2`):
   the part 2 directories with an empty allowlist and no exclusions; registered as CTest `core.r7_linux_build_part2`
   (args `part2 <repo root>`, PASS `r7_linux_build_check: OK`, TIMEOUT 300). No pins in part 2 mode.
2. New program `tests/core_standalone/r7_note_identity_check.cpp`, usage `r7_note_identity_check <fixture dir>`:
   for each song in `mgl/genres` (lofi_hiphop, pop, rnb, rock, trap; fixed list, a missing file fails), seed (1,
   20261203) and engine mode (default, boundary-aware): `mgl::parseText`, `mgl::compile` with
   `CompileOptions{seed, engineMode}` (declared family, default fallback), `analysis::seamReport` ->
   `scoredNotesSha256` and `scoredIdentitySha256`. Planted case first (FR-009). Prints one `PIN <cell> <kind> <hash>
   ok|MISMATCH` line per hash and `r7_note_identity_check: OK (20 cells, 40 pins, planted change caught)`. Registered as
   CTest `core.r7_note_identity` (TIMEOUT 600).
3. Pins: built and captured on Windows x64 MSVC Release of this branch after the MG-984 fixes and before any part 2
   edit (a capture build prints the computed values with an empty pin table, the values are pasted in, rebuilt and
   compared). Registered in `tests/fixtures/pins-manifest.json` (class determinism).
4. Fixes: the direct standard includes the part 2 scan reports (added `#include` lines only); re-run after the final
   `git merge main` (G4, G5b, G7b add part 2 files).

## Technical Context

**Language/Version**: C++20 (test programs), CMake registration
**Primary Dependencies**: mg_core (mgl parse/compile, analysis seam report), the MG-984 scanner header
**Storage**: N/A
**Testing**: 2 new core CTests; full Windows Release ctest
**Target Platform**: Windows x64 verified; Linux GCC/Clang build and Linux note identity **unverified** (MG-993)
**Project Type**: portability fixes + guard tests
**Performance Goals**: each test under 60 s on Release
**Constraints**: include-only source diff; Windows outputs byte-identical; Qt-free core; no compiler pin; dev fixtures
only, never out/r6-holdout
**Scale/Scope**: ~300 part 2 files scanned; ~21 include fixes; 40 note pins

## Constitution Check

| Principle | Result |
|---|---|
| I Windows primary, Linux additive | pass (Windows pins are the reference) |
| II Deterministic core, byte-identical outputs | pass (40 note pins + MG-984's 4 pins) |
| III Qt-free mg_core | pass (tests link mg_core only) |
| V Test-first evidence | pass (planted change, pins before edits) |
| VI Honest claims | pass (Linux unverified, SC-005) |

Post-design re-check: unchanged, pass; no NEEDS CLARIFICATION left.

## Project Structure

```text
tests/core_standalone/r7_linux_build_check.cpp    (MG-984; part2 mode used)
tests/core_standalone/r7_note_identity_check.cpp  (new)
tests/core/CMakeLists.txt                         (2 CTests)
tests/fixtures/pins-manifest.json                 (1 entry)
src/{generators,analysis,evolution,composer}/**, include/midigenesis/{generators,analysis,evolution,composer}/**
                                                  (added #include lines only)
```

## Complexity Tracking

None.
