# Implementation Plan: No studio option is dropped

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

After the existing mapping of options, one function walks over all given options and compares them with the command's parameter schema: what is missing is passed on with the
schema's type, what is unknown is refused.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; `src/cli/option_table.h` has the nearest-name rule

**Storage**: none

**Testing**: CTest: `core.r6_studio_options`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside the start of the program

**Constraints**: documented command lines keep their meaning; Qt-free

**Scale/Scope**: 145 commands

## Constitution Check

- I (native toolchains, Qt-free core): no Qt. Pass.
- II (offline, deterministic): no network. Pass.
- III, IV (modules, MIDI correctness): the rule is in one place beside the parameter check. Pass.
- V (test first): planted wrong options are refused in the test; running is left to the final test run. Pass.
- VI (honest results): settings are no longer ignored silently. Pass.
- VII (privacy, provenance): the refusal of a key on the command line comes first, as before, and its value is never repeated. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/cli/studio/studio_catalog.h, studio_catalog.cpp   # takeOptions
src/cli/studio/studio_core.cpp                        # call it; yes/no parameters in the parser
tests/cli/studio/catalog/options_check.cpp            # the test
```

**Structure Decision**: the existing mapping stays, because it holds special cases; the new function covers the rest.

## Complexity Tracking

No violation.
