# Implementation Plan: Find a genre profile by text and metre

**Branch**: `feat/b1000-commands` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

One library function answers which profiles fit a text and a metre; `presets` prints its answer. The words come from the table that prompts already use.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `cli.presets.search_and_meter_filter`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: no output change without options; Qt-free core; no network

**Scale/Scope**: the files below

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network; the same input gives the same notes. Pass.
- III, IV (modules, MIDI correctness): existing modules are extended. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): what is not done is named in the spec. Pass.
- VII (privacy, provenance): nothing new is sent or collected. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/generators/preset_alias.h   # findPresetIds
src/generators/preset_alias.cpp
src/cli/main.cpp                                # cmdPresets, option table, usage text
tests/cli/presets_search.cmake                  # cli.presets.search_and_meter_filter
docs/cli/README.md
```

## Complexity Tracking

No violation.
