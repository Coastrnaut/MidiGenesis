# Implementation Plan: mg_core part 1 portable for GCC and Clang

**Branch**: `feat/mg-983-985-linux-build` (group L1) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

1. Scanner `tests/core_standalone/r7_portable_source.h` (header-only, Qt-free, shared with MG-985): strips comments
   and string/character/raw-string literals (newlines kept for line numbers), reads `#include` lines, follows quoted
   includes that resolve under the including file's folder, `include/` or `src/` (closure), and applies five rules:
   win-header, msvc-construct, ms-crt, platform-macro (allowlist with stale-entry check), std-header (token map
   `std::NAME` / macro name -> header, C-header equivalents accepted). No std::regex in the hot path (token scan).
2. Test program `tests/core_standalone/r7_linux_build_check.cpp`, usage `r7_linux_build_check part1|part2 <repo root>
   [<fixture dir>]`: self-test (6 planted texts + 1 comment/literal-only text), scan of the part's directories, and for
   part1 the 4 dev-fixture pins (mgl compile -> `midi::writeSmf(midi::compositionToSmf(c))` SHA-256; `mgl::formatSource`
   canonical text SHA-256). Registered in tests/core/CMakeLists.txt as `core.r7_linux_build_part1` (PASS
   `r7_linux_build_check: OK`, TIMEOUT 300).
3. Pins taken from the Windows Release build of this branch before any part 1 source edit (base: main 3b357b5b3 merged
   at c0ef695dc plus MG-983, which changes no MSVC flag) and added to tests/fixtures/pins-manifest.json (class
   determinism).
4. Fixes: add the missing direct standard includes at the 27 review sites (added `#include` lines only).

## Technical Context

**Language/Version**: C++20 (test program), CMake registration
**Primary Dependencies**: mg_core (mgl parse/compile/format, midi SMF writer, sha256Hex)
**Storage**: N/A
**Testing**: 1 new core CTest; full Windows Release ctest
**Target Platform**: Windows x64 verified; Linux GCC/Clang build of part 1 **unverified** (MG-993)
**Project Type**: portability fixes + guard test
**Performance Goals**: test under 30 s
**Constraints**: include-only source diff; Windows outputs byte-identical; Qt-free core; no compiler pin
**Scale/Scope**: ~350 part 1 files scanned; 27 include fixes; 4 pins

## Constitution Check

| Principle | Result |
|---|---|
| I Windows primary, Linux additive | pass |
| II Deterministic core, byte-identical canonical MIDI | pass (pins) |
| III Qt-free mg_core | pass (test links mg_core only) |
| V Test-first evidence | pass (planted self-test, pins before edits) |
| VI Honest claims | pass (Linux build unverified, SC-005) |

Post-design re-check (/speckit-plan run): unchanged, pass; no NEEDS CLARIFICATION left in Technical Context.

## Project Structure

```text
tests/core_standalone/r7_portable_source.h        (new, shared with MG-985)
tests/core_standalone/r7_linux_build_check.cpp    (new)
tests/core/CMakeLists.txt                         (register)
tests/fixtures/pins-manifest.json                 (4 determinism pins)
src/{core,midi,mgl,theory,export}/*, include/midigenesis/{core,export}/*   (added #include lines only)
```

## Complexity Tracking

None.
