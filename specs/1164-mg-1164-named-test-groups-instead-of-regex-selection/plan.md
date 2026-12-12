# Implementation Plan: Named test groups instead of regex selection

**Branch**: `round8/specs` (spec folder `specs/1164-mg-1164-named-test-groups-instead-of-regex-selection`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1164-mg-1164-named-test-groups-instead-of-regex-selection/spec.md`

## Summary

Add the `governance_docs` label to every `governance.*`/`docs.*` test, switch the preset filters from name patterns to
plain labels (`governance_docs`, `tier_fast`, `tier_gate`, `tier_extended`, `tier_release`), add
`<configure-preset>-governance-docs` test presets, replace the gate's `GATE_TEST_REGEX` with `GATE_TEST_LIST` /
`GATE_TEST_LABEL`, move the macOS core job's `-E` pattern to the label, rewrite the 12 RP-227 engineering doc lines, and
guard all of it with a new `mg_repo_check test-selection` subcommand (`governance.no_regex_test_selection`). Proof is a
sorted before/after name list per affected preset with diff 0. The CLAUDE.md rewrite is drafted in spec.md only; the
lead commits it after the owner confirms.

## Technical Context

**Language/Version**: CMake 3.28+ (labels, presets), C++20 (`mg_repo_check`), YAML workflows

**Primary Dependencies**: MG-1014 tier labels (present: `tier_*` filters exist in CMakePresets.json), MG-1036 selection by name list, RP-227 `doc-patterns.tsv`

**Storage**: `tests/governance/test_selection/{maintained-engineering-docs.txt, planted/}`; evidence lists in the feature's `evidence/` folder

**Testing**: `governance.no_regex_test_selection` and its negative companion; `ctest --preset <p> -N` before/after lists

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: build configuration and docs

**Performance Goals**: check under 10 s

**Constraints**: same test set per preset (diff 0); CLAUDE.md never edited by the implementing agent before owner confirmation, research section never; research docs and records not edited or scanned

**Scale/Scope**: 9 core test presets with a name-pattern exclusion and 12 tier presets with an anchored label filter in CMakePresets.json; gate.cmake `-R`/`-E` at lines 566-573; macos-ci.yml line 221 `-E '^(governance|docs)\.'`; CLAUDE.md engineering lines 83, 96, 100, 122 (line 385 is the research section, untouched); 12 RP-227 doc lines

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | CMake labels and a C++ check |
| II Deterministic | PASS | same selected set, proven by list diff |
| V Test-first evidence | PASS | before lists captured first; planted fixtures |
| VII Provenance | PASS | dated records keep their commands |

## Project Structure

```text
specs/1164-mg-1164-named-test-groups-instead-of-regex-selection/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/{named-groups.md, test-selection-check.md}
├── evidence/ (before/after lists)
└── tasks.md

CMakePresets.json; cmake/gate.cmake; .github/workflows/{linux-ci,macos-ci,windows-ci}.yml
tests/CMakeLists.txt (label assignment for governance.*/docs.*)
tools/repo_check/checks/test_selection.cpp
tests/governance/test_selection/{maintained-engineering-docs.txt, test_selection.cmake, planted/}
docs/reference/test-groups.md (FR-011 reference)
12 RP-227 doc lines (engineering-owned files under docs/lab)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/named-groups.md](contracts/named-groups.md), [contracts/test-selection-check.md](contracts/test-selection-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
