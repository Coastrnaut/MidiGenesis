# Implementation Plan: MG-4782 write-manifest never replaces a manifest without --overwrite

**Branch**: `feat/mg-4780-4798-group` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`cmdWriteManifest` checks, before `writeFiles` and before any write (dry runs included), that `OUT/manifest.json` does
not exist unless `--overwrite` is given; otherwise `studio.output.exists`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: std::filesystem | **Storage**: files under --out
**Testing**: CTest `cli.r7_theory_fixtures` (tests/theory/fixtures/theory_fixtures_check_cli.cmake) with synthetic
definitions | **Target Platform**: Windows, Linux, macOS | **Project Type**: CLI
**Performance Goals**: none | **Constraints**: output bytes unchanged with --overwrite or no manifest | **Scale/Scope**: one function

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++/CMake only, MSVC/Ninja presets, no new language |
| II Local-first, offline, deterministic core | Pass: no network, no provider; studio CLI only |
| III Modular engines | Pass: no new engine or integration |
| IV Verified MIDI correctness | Pass: no MIDI writer change; MGL 1 and CHART 1-3 songs untouched |
| V Proportionate, honest verification | Pass: a test and a plant per acceptance point; tasks ticked only from logs |
| VI Honest quality | Pass: no quality claim |
| VII Provenance, privacy, licence | Pass: synthetic data in temporary folders only |

## Design

1. In `cmdWriteManifest` (src/cli/studio/studio_theory_fixtures.cpp:332), after the tree is read and before
   `writeFiles`: when `symlink_status(OUT/manifest.json)` exists and `--overwrite` is not set, return
   `studio.output.exists` "manifest.json under --out already exists and was not changed; pass --overwrite; nothing was
   written". When the dev folder would also be refused, `writeFiles` keeps its message and the manifest is named in it.
2. The `--overwrite` description gains "and replace manifest.json".

## Plants

- P4782-1 `manifest-trunc.patch`: remove the check -> the new CLI case red (manifest bytes changed).

## Project Structure

src/cli/studio/studio_theory_fixtures.cpp; tests/theory/fixtures/theory_fixtures_check_cli.cmake.

## Complexity Tracking

None.
