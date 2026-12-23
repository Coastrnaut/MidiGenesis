# Implementation Plan: MG-2390 Extends MG-234 Bass interaction

**Branch**: `feat/r7-g110-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two QTest slots join the MG-234 suite (tests/unit/test_bass_interaction.cpp) and reuse its `properties()` and
`validInputs()`: `crossFamilyIndependence` runs the 28 accompaniment (at_* 6, comp_* 5), pad (pad_voice_led, pad_evolving_sparse, drone_fifths) and arpeggio
(ax_* 6, arp_* 8) strategies on the 5 bass inputs x seeds 1..5 through the builtin registry, counts refusals and empty
outputs per strategy, requires notes on at least one run per strategy, and requires each of the 6 bass properties to
fail on at least one run per strategy; it prints one summary line. `crossFamilyPlanted` applies the same separation
routine to a vacuous property (always true) and requires it to be reported. No product code changes.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core generators registry, QtTest (mg_qt_tests)
**Storage**: none | **Testing**: CTest slots on mg_qt_tests | **Target Platform**: Windows, Linux, macOS
**Project Type**: library test | **Performance Goals**: 28 x 25 runs, well under the 300 s timeout
**Constraints**: no generator, golden or fingerprint change | **Scale/Scope**: 1 test file, 1 CMake file

## Constitution Check

- II deterministic core: seeded runs only. Pass.
- V proportionate verification: the residual is evidence quality, met by a planted-caught test. Pass.
- IV/VI: generators untouched; baseline fingerprints unchanged (the suite's existing slot keeps checking). Pass.
Post-design: pass.

## Project Structure

```text
specs/2390-mg-2390-extends-mg-234-bass-interaction/ plan.md research.md data-model.md quickstart.md contracts/separation-check.md
tests/unit/test_bass_interaction.cpp     slots crossFamilyIndependence, crossFamilyPlanted
tests/qt/CMakeLists.txt                  backlog.r8_117.ac01, backlog.r8_117.ac01_planted
tests/governance/gate_core_step/core-step-dropped-tests.tsv  rows only if the core filter drops them
```

## Complexity Tracking

None.
