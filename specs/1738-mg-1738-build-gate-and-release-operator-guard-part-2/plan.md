# Implementation Plan: Licence register primary sources (MG-1738)

**Branch**: `feat/g-build-release` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add a `licence_sources` list to the FluidSynth (DC-07) and SoundFonts (DC-08) claims in the distribution claim register
and a rule in the existing `mg_repo_check distribution` check that refuses an in-scope claim without a primary licence
source, with a third-party-summary source, an unknown kind or a malformed field. Four planted cases join the check's
self-test. Review register rows 11 and 15 name the same primary sources. The acceptance test
`backlog.cap_0271.ac02_licence_register_primary_sources` runs the self-test (live register plus planted cases).

## Technical Context

**Language/Version**: C++20 (mg_repo_check), JSON, Markdown, CMake test registration
**Primary Dependencies**: none new (the check's own JSON reader)
**Storage**: `docs/lab/engineering/licenses-review/distribution-claims.json`
**Testing**: CTest `governance.distribution` (existing self-test) and the new backlog test
**Target Platform**: all three (the check is portable C++; no files outside the repository are read)
**Project Type**: repository tooling; no product code
**Performance Goals**: n/a (the self-test runs in seconds)
**Constraints**: no download, no new dependency, no package change; the reviewed licence files stay outside the repo
**Scale/Scope**: 2 claims, 4 planted cases

## Constitution Check

- VII Provenance, privacy and licence preservation: strengthens licence provenance. PASS
- V Proportionate verification: one rule in an existing check, four planted cases. PASS
- Tooling is C++/CMake (no new Python). PASS
Post-design: PASS.

## Project Structure

```text
specs/1738-mg-1738-build-gate-and-release-operator-guard-part-2/  spec, plan, research, data-model, contracts, quickstart
tools/repo_check/checks/distribution.cpp                  # rule in checkRegister; planted cases in cases()
docs/lab/engineering/licenses-review/distribution-claims.json   # DC-07, DC-08 licence_sources
docs/lab/engineering/licenses-review/review-register.md   # rows 11 and 15
tests/repo_check/batches/r6-281.cmake                     # backlog.cap_0271.ac02_licence_register_primary_sources
tests/governance/gate_core_step/core-step-dropped-tests.tsv     # row, if the core filter drops the new test
```

## Complexity Tracking

None.
