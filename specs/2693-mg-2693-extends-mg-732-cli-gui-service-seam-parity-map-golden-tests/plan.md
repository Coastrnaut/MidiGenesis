# Implementation Plan: MG-2693 independent census and planted parity proof

**Branch**: `feat/r7-g057-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2693-mg-2693-extends-mg-732-cli-gui-service-seam-parity-map-golden-tests/spec.md`

## Summary

A new Qt-free check program `mg2693_parity_census_check` (tests/cli/studio/parity/parity_census.cpp) with two modes.
`ac01 <root>`: the audit summary has 0 violations and 0 unmapped; every legacy, MCP and experiment row with coverage
`studio` names a live command (`st::builtinRegistry()`); the CLI reference (`### studio <name>` under `## Commands`) and
the command catalog (`## studio <name>`) list exactly the live commands. `ac02 <root>`: four IA sets (compiled catalogue
`mg::shell::embeddedIaCatalogue()`, the catalogue file, the parity map `ia`, the audit `ia` rows) of actions and
dialogs are equal, with a count line each; live commands equal the map's commands; the four MG-732 test names appear
exactly once as `add_test(NAME <name>` in parity.cmake; the dry-run cases (static scan of parity_check.cpp
`dry.push_back({"<cmd>"`) are seam commands, and seam commands without one are printed. A new mode
`golden-planted <root> <scratch> <transcript>` of `r6_cli_parity_check` sets a plant offset that the plan-apply case adds
to its direct seed, runs the golden cases, and passes only when exactly plan apply is DIFFERENT; it then runs the
existing planted map faults. CTest: backlog.r8_420.ac01..ac03 in parity.cmake.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_studio_cli (command registry), mg_core (IA catalogue, JSON), existing r6_cli_parity_check
**Storage**: reads committed files only; scratch output under the build tree
**Testing**: CTest backlog.r8_420.ac01..ac03 via mg_core_tests
**Target Platform**: Windows x64 of record; Linux and macOS dev
**Project Type**: governance and verification checks
**Performance Goals**: each mode under 30 s
**Constraints**: Qt-free, offline, no committed file changes, the golden default path unchanged (offset 0)
**Scale/Scope**: 190 commands, 153 IA items today

## Constitution Check

- I: CMake and C++ only. PASS
- II: offline, deterministic. PASS
- V: three checks, each with its fault or plant. PASS
- VI: verification by construction, never claim support (MG-732 wording kept). PASS
Post-design re-check: PASS.

## Project Structure

```text
specs/2693-.../ spec.md plan.md research.md data-model.md quickstart.md contracts/census.md checklists/ tasks.md
tests/cli/studio/parity/parity_census.cpp     # new
tests/cli/studio/parity/parity_check.cpp      # golden-planted mode, plant offset in the plan apply case
tests/cli/studio/parity/parity.cmake          # program and three tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if the core filter drops the tests
```

**Structure Decision**: beside the MG-732 checks, in the same folder.

## Complexity Tracking

None.
