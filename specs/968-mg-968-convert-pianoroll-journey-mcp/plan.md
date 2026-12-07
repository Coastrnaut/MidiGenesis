# Implementation Plan: Convert the piano-roll and journey oracles and the MCP checks to C++/CTest

**Branch**: `feat/mg-966-969-harness-base` (group HA) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Seven Python files under tests/scripts/ become C++ programs (six) and a cmake -P generator (one) beside them, registered
through `mg_r7_converted_test` in their current CMake files with the same `add_test` names and properties, each with
its evidence in `specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/` and deleted in the same commit.

| Old | New source | Runner / form | Registered in | ALLOW_LINKS | Subject |
|---|---|---|---|---|---|
| pianoroll_drums_oracle.py | tests/scripts/pianoroll_drums_oracle.cpp | mg_core_tests `pianoroll_drums_oracle` | tests/pianoroll.cmake | none | pianoroll_drums_check; include/midigenesis/pianoroll/* |
| pianoroll_keyboard_oracle.py | tests/scripts/pianoroll_keyboard_oracle.cpp | mg_core_tests `pianoroll_keyboard_oracle` | tests/pianoroll.cmake | none | pianoroll_keyboard_check; include/midigenesis/pianoroll/* |
| round5_journey_oracles.py | tests/scripts/round5_journey_oracles.cpp | mg_core_tests `round5_journey_oracles` | tests/round5_journeys.cmake (both names) | none | committed journey oracles; mg_mcp, mg_core |
| round5_cli_journey.py | tests/scripts/round5_cli_journey.cpp | mg_core_tests `round5_cli_journey` | tests/round5_journeys.cmake | none | midigenesis_ws (subprocess); mg_workspace_qt, mg_ws_cli |
| mcp_end_to_end.py | tests/scripts/mcp_end_to_end.cpp | mg_core_tests `mcp_end_to_end` | tests/mcp/CMakeLists.txt | none | midigenesis_mcp (subprocess); mg_mcp |
| mcp_interactive_check.py | tests/scripts/mcp_interactive_check.cpp | mg_core_tests `mcp_interactive_check` | tests/mcp/CMakeLists.txt | none | midigenesis_mcp (subprocess); mg_mcp |
| mcp_adversarial_fixture.py | tests/scripts/mcp_adversarial_fixture.cmake | cmake -P (generator) + `mcp.adversarial_fixture_fresh` | tests/mcp/CMakeLists.txt | n/a | tests/fixtures/mcp/fuzz/adversarial.jsonl |

A planted stand-in program `mcp_buffering_standin` (mg_core_tests, tests/scripts/standins/) answers only after stdin
closes; it is used only by mutation cases of the interactive check.

## Technical Context

**Language/Version**: C++20; CMake >= 3.25 script mode
**Primary Dependencies**: MG-966 tests/harness (Session for MCP stdio, subprocess, json_canon, sha256, report)
**Storage**: work folders under the tests build folder; committed fixtures read only
**Testing**: seven existing CTest names + `mcp.adversarial_fixture_fresh`; mutation runs; property comparison
**Target Platform**: Windows x64 (record); portable sources
**Project Type**: test conversion
**Performance Goals**: within current TIMEOUTs (300, 120, unset)
**Constraints**: T1 (no product header or library; reference data hand-written), T2, Python canonical JSON text
reproduced exactly (FR-005), fixtures byte-unchanged, no network (stdio only)
**Scale/Scope**: ~1,000 lines of C++ and ~80 lines of cmake -P replacing 877 Python lines

## Constitution Check

| Principle | Result |
|---|---|
| II Offline (MCP over stdio, scripted mocks only, no provider) | pass |
| V Evidence (maps, mutation logs, fixture freshness) | pass |
| VI Honest quality (mocks labelled; counts unchanged; OK only on success) | pass |
| VII Privacy (journey records keep redaction; no user paths in evidence) | pass |
| C++/CMake tooling | pass |

Post-design re-check: pass.

## Project Structure

```text
specs/968-mg-968-convert-pianoroll-journey-mcp/ (plan, research, data-model, quickstart, contracts/conversions.md, evidence/ at implement)
tests/scripts/*.cpp, tests/scripts/mcp_adversarial_fixture.cmake, tests/scripts/standins/mcp_buffering_standin.cpp
tests/pianoroll.cmake, tests/round5_journeys.cmake, tests/mcp/CMakeLists.txt (registration lines)
tools/repo_check/checks/no_python_tooling.cpp (pending-list lines, serialized with MG-967/969)
```

## Ordering

After MG-966 T003-T018. Order: pianoroll oracles (simplest), adversarial generator + freshness, interactive check, end-to-end,
journey checker, process journey.
