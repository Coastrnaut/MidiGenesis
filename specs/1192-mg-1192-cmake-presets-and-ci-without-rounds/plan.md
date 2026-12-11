# Implementation Plan: CMake, presets and CI without rounds

**Branch**: `round8/specs` (spec folder `specs/1192-mg-1192-cmake-presets-and-ci-without-rounds`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1192-mg-1192-cmake-presets-and-ci-without-rounds/spec.md`

## Summary

Clear round wording from four areas (cmake/, CMakePresets.json, root CMakeLists.txt, .github/) by kind: reword
comments (kind 1), follow MG-1165's name map for test names and sub-commands with aliases (kinds 2, 3), keep record
paths (kind 4), classify other meanings (kind 5). Move the integration review schema to `mg.integration/2` with the
reader accepting both strings. No preset, workflow, job or test name changes; all three CIs green.

## Technical Context

**Language/Version**: CMake scripts, JSON presets, GitHub Actions YAML; test-program sub-command aliases in the C++ test drivers that own them

**Primary Dependencies**: MG-1184/1185 (inventory, check, ratchet, `engineering-other-meanings.txt`); MG-1165 (name map with `test` and `subcommand` rows)

**Storage**: none new

**Testing**: `ctest -N` and `ctest -N -R <regex>` before/after; `cmake --list-presets`; the integration review tests; `governance.no_round_wording`; windows-ci, linux-ci, macos-ci

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: repository cleanup

**Constraints**: behaviour unchanged; preset, workflow and job names unchanged; no invented ids; registration paths and record paths untouched

**Scale/Scope**: 154 raw lines in 47 files (baseline), five kinds

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | no toolchain change; three CIs must stay green |
| II Deterministic | PASS | same test list; regexes select the same names |
| VI Honest claims | PASS | ids only kept or taken from the ledger, never invented |
| VII Provenance | PASS | record paths kept; schema reader accepts the old string |

## Project Structure

```text
specs/1192-mg-1192-cmake-presets-and-ci-without-rounds/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/integration-review-schema.md
└── tasks.md

cmake/*.cmake, cmake/owner/*, CMakePresets.json, CMakeLists.txt, .github/workflows/*.yml, .github/macos/*
cmake/integration_review.cmake (schema reader), cmake/integration_review_legacy_schema.txt (the one kept old string)
tests/governance/<r8 or its MG-1188 name>/integration_common.cmake, integration_allowed_paths.cmake (writers, planted old file)
docs/lab/history-words/engineering-other-meanings.txt (phrase additions)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/integration-review-schema.md](contracts/integration-review-schema.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
