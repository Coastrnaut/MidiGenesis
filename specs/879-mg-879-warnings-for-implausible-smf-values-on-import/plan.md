# Implementation Plan: Warnings for implausible SMF values on import

**Branch**: `feat/mg-740-886-replay-cli-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`midi::smfToComposition` (Qt-free core) gains four plausibility checks that only append `ImportWarning`s (with a new
`value` field) and never change the imported song. A core helper `describeImportWarning` gives the one-line form of the
Clarifications. `midigenesis validate`, `ws::readLegacy` (used by `midigenesis_ws import` and the studio command family)
print the new codes one per value; every other warning keeps its current text.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: none new
**Testing**: `core.r6_smf_plausibility` (mg_core_tests program: in-memory SMF files at and beyond each threshold, plus
every tracked `.mid` in the repository except the planted set); `cli.r6_smf_plausibility_warnings` (cmake -P on the
planted files through `midigenesis validate`, `midigenesis_ws import` text and `--json`)
**Constraints**: mg_core Qt-free; no change to imported content; other warning lines byte-identical
**Scale/Scope**: smf.h/.cpp, legacy_import.cpp, main.cpp (validate), 4 planted fixtures, 2 tests, docs

## Constitution Check

- Qt-free core: checks live in src/midi (mg_core); PASS.
- Offline, no provider: PASS.
- Preserve historical fixture hashes: imports unchanged (FR-003), checked on all repository MIDI files; PASS.
- Product-facing codes documented (docs/cli/README.md thresholds table); PASS.

## Design

| Piece | File | Change |
|---|---|---|
| Warning value | include/midigenesis/midi/smf.h | `ImportWarning::value` (string, empty for older codes); `kPlausibleMinBpm=10`, `kPlausibleMaxBpm=1000`, `kPlausibleMaxDenominatorExponent=6`, `kPlausibleMaxBars=1024`; `bool isPlausibilityWarning(code)`; `std::string describeImportWarning(const ImportWarning&)` |
| Checks | src/midi/smf.cpp | tempo (us != 0 and outside 60000..6000000), meter numerator 0, denominator exponent > 6 (both read before the existing clamping), after the song is built: bar of the last event > 1024 -> `import.too_long` |
| Import lines | src/workspace/legacy_import.cpp | plausibility codes appended one per value (`describeImportWarning`), the rest aggregated as today |
| validate | src/cli/main.cpp | plausibility codes print `warning <describe>`; others unchanged |
| Fixtures | tests/fixtures/r6/smf_plausibility/{tempo_1us,meter_num0,meter_den9,too_long}.mid | committed bytes, written once by `mg_core_tests r6_smf_plausibility_check write DIR` (the test also re-creates them in memory and checks the committed bytes match) |
| Docs | docs/cli/README.md | thresholds and codes |

## Known issues

- No MCP tool imports MIDI (spec Assumptions); nothing to change there.
- The studio command family prints `LegacyRead.warnings`, so it gets the lines without a change of its own.
