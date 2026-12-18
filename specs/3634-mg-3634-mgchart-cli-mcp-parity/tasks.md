---
description: "Task list for MG-3634 MGChart CLI and MCP parity (built on main before the spec; tasks are verified, not re-built)"
---

# Tasks: MG-3634 · MGChart CLI and MCP parity (F25)

**Input**: Design documents from `specs/3634-mg-3634-mgchart-cli-mcp-parity/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/parity-map.md, quickstart.md
**Tests**: requested by the ledger acceptance ("parity tests cover every command and refusal"): `mcp.chart_cli_parity`.

## Phase 1: Setup

- [X] T001 Register the parity test `mcp.chart_cli_parity` (CLI half and `chart_cli_parity_check` program, 600 s timeout, pass text `chart_cli_parity_check: OK`) in tests/mcp/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Define the versioned map type and schema id `mg.chart.cli_mcp_parity/1` with fields cli, tool, server, cli_inputs, tool_inputs ("inline" or "opaque-id" for tools; "none" only for CLI-only rows), refusal, cancellation, status ("parity", "cli-only", "mcp-only", "pending:MG-NNNN") and note, with the breaking-change rule (FR-002: leaving parity, a removed row or a changed refusal family needs a new schema version and an MG id) in the header comment, in include/midigenesis/mcp/cli_parity.h
- [X] T003 Write the 19 rows and the JSON form in src/mcp/cli_parity.cpp (depends on T002)
- [X] T004 Write the CLI half that runs every CLI step and stores raw stdout, stderr and exit code per step (no console code page decoding) in tests/mcp/chart_cli_parity.cmake

## Phase 3: User Story 1 - same answer from CLI and tool (P1) MVP

**Independent test**: `ctest -R ^mcp\.chart_cli_parity$` sections 2-7.

- [X] T005 [US1] Add the `chart.export_midi` tool (inline `source` at most 262144 bytes, optional `credit`, base64 MIDI at most 180000 bytes, refusals `chart.export.*`) in src/mcp/tools/mgl_tools.cpp
- [X] T006 [US1] Compare chart-extract/chart.extract, chart-write/chart.write, chart-morph (catalogue after a JSON round trip, one change)/chart.morph and midi-export (with and without credit, by MIDI SHA-256)/chart.export_midi in tests/mcp/chart_cli_parity_check.cpp
- [X] T007 [US1] Compare refusals: unknown section (same code, CLI exit 5), broken chart text (same text, CLI exit 4), out-of-contract field (CLI `chart.write.request`, tool `mcp.tool.invalid_arguments`) in tests/mcp/chart_cli_parity_check.cpp
- [X] T008 [US1] Check the 262144-byte cap on both sides (one byte over refused: CLI exit 3, tool `mcp.tool.invalid_arguments`; at the cap accepted) in tests/mcp/chart_cli_parity_check.cpp and tests/mcp/chart_cli_parity.cmake
- [X] T009 [US1] Check that an expired time budget cancels chart.export_midi with `mcp.tool.timeout` and no result in tests/mcp/chart_cli_parity_check.cpp

## Phase 4: User Story 2 - no client path reaches the server (P1)

- [X] T010 [US2] Send the eight path field names to each of the six chart-text tools, a nested morph policy path and a reference path; expect `mcp.tool.invalid_arguments`; send a path string as chart text and expect a chart refusal, in tests/mcp/chart_cli_parity_check.cpp

## Phase 5: User Story 3 - experiment status, cancel and resume (P2)

- [X] T011 [US3] Share a Qt-free run reader (`runStatus`, `cancelRun`) for review-runner and lifecycle-controller workspaces in include/midigenesis/workspace/experiment_monitor.h and src/workspace/experiment_monitor.cpp
- [X] T012 [US3] Add `midigenesis experiment status|cancel WORKSPACE` and `experiment resume PLAN --workspace DIR`, and run `mg.experiment.controller/1` plans as `lifecycle run`, in src/cli/main.cpp
- [X] T013 [US3] Let `chart.experiment` in the review stdio adapter run controller plans from inline observations in the run's own folder in scripts/experiments/review/morph_stdio.py
- [X] T014 [US3] Test status (running, queued), cancel (running, finished: `monitor.cancel.not_running`), unknown folder (`monitor.run.unknown`), resume with nothing (`experiment.resume.nothing`), lifecycle status/cancel equal to `lifecycle status|cancel`, and the controller plan through `experiment`, `lifecycle run` and the adapter, in tests/mcp/chart_cli_parity.cmake and tests/mcp/chart_cli_parity_check.cpp

## Phase 6: User Story 4 - one versioned map covers every command (P2)

- [X] T015 [US4] Check the map against the registry (every `chart.*` tool has a row), the CLI usage (every chart command has a row), the adapter source (every review-stdio tool appears) and uniqueness of (cli, tool) in tests/mcp/chart_cli_parity_check.cpp
- [X] T016 [US4] Add `midigenesis revisions` (scan, show, pointer, lease, release, promote, rollback) as a CLI-only command in src/cli/revision_cli.cpp and test its reads and refusals (`revision.lease`, `experiment.lease_held`) in tests/mcp/chart_cli_parity_check.cpp

## Phase 7: Polish

- [X] T017 [P] Refresh the tool inventory and audits for chart.export_midi: docs/mcp/README.md, tests/resources/generated/mcp/tool-catalog.md, tests/fixtures/mcp/interop/tools.catalog.txt, tests/ai/boundary/free-text-fields.tsv, tests/cli/studio/audit/coverage-map.json, tests/cli/studio/toolsafety/census.golden.json
- [X] T018 Confirm the test is offline (FR-012: no provider, no network; stated in the test header) and record the passing run of `mcp.chart_cli_parity` in the product gate (gate 20261217T051341Z, .autonomy/evidence/MG-3606/20261217T051341Z/test-release.log)

## Dependencies

T001-T004 first; T003 after T002. US1 and US2 depend on T001-T004 only. US3 needs T011 before T012-T014. US4 needs T003.
Parallel: T017 with any story; US1 and US2 tasks are in one test file, so sequential.

## Implementation strategy

MVP is US1 (native pairs and refusals). US2 is the security boundary and ships with it. US3 and US4 complete the map.

## Verification (speckit-implement, 2026-12-17)

All 18 tasks were checked against main 2a88e4b76 (code landed in d221c5323..675f7f323, bc2ce6fe2, ea164d7df) and the
gate log .autonomy/evidence/MG-3606/20261217T051341Z/test-release.log (`mcp.chart_cli_parity` Passed 2.52 s;
`test_experiment_monitor` Passed). No code change was needed. The adapter comparison (T013/T014) runs only when CMake
finds a Python (src/CMakeLists.txt `MG_EXPERIMENT_PYTHON`); the gate log does not show whether it ran, so that one
comparison is verified from code, not from the gate output.
