# Implementation Plan: Convert the CLI checks and helpers to C++/CTest

**Branch**: `feat/mg-966-969-harness-base` (group HA) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Eight Python files under tests/scripts/ become product-free C++ programs beside them on `mg_core_tests`, registered
through `mg_r7_converted_test` in their current CMake files with the same `add_test` names and properties; the ninth,
`mg_unittest_parallel.py`, has no caller and is removed with a proof. Each conversion lands in one commit with its
evidence in `specs/969-mg-969-convert-cli-checks/evidence/`, the deletion, its pending-list line in
tools/repo_check/checks/no_python_tooling.cpp and its program key in tests/r6/end_user_paths/honesty-reasons.json.

| Old | New source (program on mg_core_tests) | Registered in | CTest names | Subject (SUBJECT_HEADERS / SUBJECT_LIBS) |
|---|---|---|---|---|
| adherence_cli_check.py | tests/scripts/adherence_cli_check.cpp | tests/brief_adherence.cmake | cli.adherence | midigenesis (subprocess); include/midigenesis/adherence*, mg_mcp, mg_core |
| album_cli_check.py | tests/scripts/album_cli_check.cpp | tests/workspace_cli.cmake | workspace.album_cli | midigenesis_ws (subprocess); src/workspace album headers, mg_workspace_qt, mg_ws_cli |
| analyze_all_check.py | tests/scripts/analyze_all_check.cpp | tests/cli/CMakeLists.txt | cli.analyze_all_metrics | midigenesis analyze; metric registry headers, mg_core |
| cli_option_check.py | tests/scripts/cli_option_check.cpp | tests/cli/CMakeLists.txt and tests/workspace_cli.cmake | cli.option_needs_value, cli.unknown_option, workspace.cli_option_needs_value, workspace.cli_option_unknown | option tables of both programs; mg_ws_cli, mg_core |
| compose_cli_check.py | tests/scripts/compose_cli_check.cpp | tests/revision_route.cmake | workspace.ws_compose_cli | midigenesis_ws compose; mg_workspace_qt, mg_ws_cli, mg_mcp |
| r6_export_report_check.py | tests/scripts/r6_export_report_check.cpp | tests/cli/CMakeLists.txt | cli.r6_export_report | midigenesis export; export report headers, mg_core |
| r6_version_json_check.py | tests/scripts/r6_version_json_check.cpp | tests/playback/CMakeLists.txt | cli.r6_version_json | three programs' `--version --json`, cmake/MidiGenesisBuildProvenance.cmake; build provenance headers |
| midi_info.py | tests/scripts/midi_info.cpp | tests/cli/CMakeLists.txt | cli.generate_profile_metre_{jazz_waltz,celtic_jig,synthwave}_check | generated SMF; include/midigenesis/midi/*, mg_core (smf code never used) |
| mg_unittest_parallel.py | none (removed with evidence/mg_unittest_parallel.removal-proof.txt) | none | none | none |

ALLOW_LINKS is empty for all eight; every program links only `mg_test_harness`.

## Technical Context

**Language/Version**: C++20; CMake >= 3.25 script mode
**Primary Dependencies**: MG-966 tests/harness (subprocess with environment and timeout, files and sha256, json_canon,
report); no product code
**Storage**: work folders under the tests build folder; committed fixtures read only
**Testing**: 13 existing CTest names converted; mutation runs; property comparison; `governance.r6_test_honesty`
**Target Platform**: Windows x64 (record); portable sources
**Project Type**: test conversion
**Performance Goals**: within current TIMEOUTs (300, 600, unset)
**Constraints**: T1, T2, OK-line rule, fixtures byte-unchanged, no network, git only on a local temporary repository
**Scale/Scope**: ~1,300 lines of C++ replacing 951 Python lines (+ 100 removed)

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake | pass |
| II Offline (local processes only; compose check requires zero provider calls) | pass |
| V Evidence (maps, mutation logs, removal proof, property comparison) | pass |
| VI Honest quality (OK only on success; honesty reasons kept current; counts unchanged) | pass |
| VII Privacy (version JSON check keeps its no-path, no-user-name rule) | pass |
| C++/CMake tooling (Python removed) | pass |

Post-design re-check: pass.

## Project Structure

```text
specs/969-mg-969-convert-cli-checks/ (plan, research, data-model, quickstart, contracts/conversions.md, evidence/ at implement)
tests/scripts/*.cpp (eight programs), tests/scripts/standins/cli_mutant.cpp (mutation stand-in)
tests/brief_adherence.cmake, tests/workspace_cli.cmake, tests/cli/CMakeLists.txt, tests/revision_route.cmake,
tests/playback/CMakeLists.txt (registration lines); tests/CMakeLists.txt and tests/journeys/r6/journeys.cmake (comment lines)
tools/repo_check/checks/no_python_tooling.cpp, tests/r6/end_user_paths/honesty-reasons.json (serialized with MG-967/968)
```

## Ordering

After MG-966 T003-T018. Order: midi_info (smallest, proves the honesty-entry change), analyze_all, r6_export_report,
adherence, cli_option (four names), r6_version_json, compose, album; mg_unittest_parallel removal any time (no build
needed for the proof's source search; the test-list search uses the configured build).
