# Implementation Plan: "Each climax higher than the last" holds, or the words say where it does not

**Branch**: `audit/tests-3` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5340-mg-5340-climaxes-rise-short-passages/spec.md`, option A (ruling 532)

## Summary

One text changes: the description of the engine `ne_multiple_climaxes`. The existing test then goes through every length from 4 to 64
bars. No music changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `test_narrative_energy`

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: C++ library

**Performance Goals**: none

**Constraints**: no note, kept value, engine version or stored song changes

**Scale/Scope**: one text, one test, one amendment

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No platform code. |
| II Offline, deterministic core | The formula is not touched. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | The notes stay byte for byte. |
| V Honest verification | Test first; the lengths in the text are checked one by one. |
| VI No unsupported claims | The claim gets narrower and true. |
| VII Privacy and licence | Nothing is stored or shown about a person. |

No violation, before and after the design.

## Design by FR

- **FR-001**: the description in `src/generators/narrative_energy.cpp`.
- **FR-002**: `specs/245-mg-245-narrative-energy-planning/amendments/001.md`.
- **FR-003**: `tests/unit/test_narrative_energy.cpp`: the part "Other spans than 24 bars" goes through 4 to 64 bars, without leaving
  lengths out, and compares the lengths without a full rise with those of the text.
- **FR-004**: nothing else is edited.

## Project Structure

```text
src/generators/narrative_energy.cpp                              the description
tests/unit/test_narrative_energy.cpp                             all lengths, and the text itself
specs/245-mg-245-narrative-energy-planning/amendments/001.md     scenario 4 of MG-245
```

**Structure Decision**: an existing test is extended, so no registration changes. No data model and no contract: no command, format or
stored data changes.

## Notes

- `tests/resources/generated/reference/catalog/strategies.md` shows the description (line 542). It is a generated list and is renewed by
  the lead after the build. Until then the check of that list is red.
- `mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
