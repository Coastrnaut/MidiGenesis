# Implementation Plan: Plain test names without round prefixes

**Branch**: `round8/specs` (spec folder `specs/1165-mg-1165-plain-test-names-without-round-prefixes`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1165-mg-1165-plain-test-names-without-round-prefixes/spec.md`

## Summary

After MG-1033's moves and MG-1087's retirements, take the baseline of registered names and labels with a round token
(about 680 names), build `tests/test-rename-map.tsv` from the MG-1163 audit capabilities, rename every registration and
label in one change, update every live place that names a test (CI workflows, gate lists, CMake presets, maintained
docs), teach `mg_ledger` record, premerge and evidence to resolve old names through the map, and guard the result with
a new `mg_ledger test-names` command run as `governance.test_names_plain`. Protected files change 0 bytes.

## Technical Context

**Language/Version**: CMake (registrations), C++20 (`mg_ledger` name lookup and check)

**Primary Dependencies**: MG-1033 (moves), MG-1087 (retirements, relabel), MG-1163 (audit capabilities), MG-1164 (named groups), RP-233 terms and allow-list, now in `docs/lab/history-words/` (MG-1184: research-terms.txt and the union of the allow-lists)

**Storage**: `tests/test-rename-map.tsv`; planted fixtures `tests/governance/test_names/planted/`; evidence lists in the feature folder

**Testing**: `governance.test_names_plain` and `governance.test_names_plain_negative`; manifest resolution report; protected-set hash diff

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: build configuration rename plus ledger tool lookup

**Performance Goals**: check under 30 s (it lists registered tests from a configured tree)

**Constraints**: FR-007 protected set unchanged; research docs not edited; ledger records and manifests not rewritten

**Scale/Scope**: about 680 names plus labels; every recorded gate manifest under `.autonomy/evidence` and tracked manifests

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ in mg_ledger |
| II Deterministic | PASS | map sorted; same test count |
| VII Provenance | PASS | records keep old names; resolved by map, never rewritten |

## Project Structure

```text
specs/1165-mg-1165-plain-test-names-without-round-prefixes/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/{rename-map.md, test-names-check.md}
└── tasks.md

tests/test-rename-map.tsv
tests/**/CMakeLists.txt and *.cmake (registrations and labels)
tools/ledger/ (name lookup in record, premerge, evidence; new `test-names` command)
tests/governance/test_names/{planted/, test_names.cmake}
.github/workflows/*.yml, CMakePresets.json, gate lists, maintained docs naming tests
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/rename-map.md](contracts/rename-map.md), [contracts/test-names-check.md](contracts/test-names-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
