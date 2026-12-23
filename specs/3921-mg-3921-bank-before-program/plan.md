# Implementation Plan: Bank select comes before the program (MG-3921)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Split of**: MG-2119 part b ([plan §b](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/plan.md))

## Summary

Write the test first (`backlog.cap_0502.ac03_bank_select_before_program`). In `compositionToSmf` (src/midi/smf.cpp, V3 branch), the
tick-0 bank group is gathered by a stable partition that keeps the stored order of controller 0 and 32. The fix is one more stable
partition inside the bank group: controller 0 before controller 32. V1 and V2 are untouched.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (midi/smf); no Qt
**Testing**: new mg_core_tests program `bank_order_roundtrip_check`
**Constraints**: V3 only; files whose bank already has the MSB first keep their bytes (FR-004)
**Scale/Scope**: about 3 lines of product code, one test file, registration and one tsv row

## Constitution Check

- Qt-free core, offline, planted fault `program-first`. Pass.
- Byte identity: only songs that store the LSB before the MSB at tick 0 change; that is the defect (spec Assumptions). Pass with
  this documented change.

## Project Structure

```text
src/midi/smf.cpp                                     # V3 bank group: controller 0 before 32
tests/core_standalone/bank_order_roundtrip_check.cpp # new
tests/core/CMakeLists.txt                            # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Goldens

Before the change, look for committed MIDI hashes of songs with a tick-0 bank (tests/fixtures, test sources). The MG-3552 and F3-05
tests store the MSB first; they keep their bytes.
