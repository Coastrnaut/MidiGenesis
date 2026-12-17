# Implementation Plan: MG-3634 · MGChart CLI and MCP parity (F25)

**Branch**: `speckit/f-surfaces` (code on main: d221c5323..675f7f323) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3634-mg-3634-mgchart-cli-mcp-parity/spec.md`

## Summary

The feature is built and passed the product gate 20261217T051341Z. This plan records the built design: one versioned
parity map in the MCP library, one new native tool (`chart.export_midi`), experiment status/cancel/resume on the CLI
through a shared Qt-free run monitor (also read by the MG-3635 studio panel), and one CTest test
(`mcp.chart_cli_parity`) in two halves: a CMake script that runs the real `midigenesis` CLI and writes raw bytes to a
work folder, and an in-process program that runs the same requests through the tool registry and compares.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); CMake 3.25 script for the CLI half of the test
**Primary Dependencies**: mg_core (chart, MIDI, JSON, experiment controller), mg_mcp (tool registry); no Qt
**Storage**: files only: the person's files on the CLI side; run workspaces (`experiment.json`/`result.json` or
`plan.json`/`run.json`) and the MG-3632 revision store
**Testing**: CTest `mcp.chart_cli_parity` (runs in the gate's test-product step), fixture `tests/fixtures/chart/funk-002.mgchart`
**Target Platform**: Windows x64 of record; Linux and macOS development platforms
**Project Type**: native library + CLI + stdio MCP server
**Performance Goals**: test under its 600 s timeout; each CLI step bounded at 120 s
**Constraints**: offline; tools never accept a client path; chart text cap 262144 bytes; MIDI base64 cap 180000 bytes
**Scale/Scope**: 19 map rows; 10 native tools mapped; 5 review stdio tools checked by presence

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only; the test's CLI half is a CMake script, no new language |
| II Offline deterministic core | Pass: the run monitor lives in src/workspace (Qt-free, part of the core link closure); no network |
| III Modular, safe integrations | Pass: tools take inline data or opaque ids; path fields refused; no file tools for a model |
| IV Verified MIDI | Pass: tool MIDI compared by SHA-256 with the CLI's file; broken chart text refused on both sides |
| V Proportionate verification | Pass: one focused test; the stdio adapter comparison is skipped and says so without Python |
| VI Honest claims | Pass: no quality claims |
| VII Provenance, privacy | Pass: no private data in fixtures; synthetic run workspaces |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3634-mg-3634-mgchart-cli-mcp-parity/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/parity-map.md
└── checklists/
```

### Source Code (as built)

```text
include/midigenesis/mcp/cli_parity.h            the map type, kCliParitySchema, chartCliParity(), chartCliParityJson()
src/mcp/cli_parity.cpp                          the 19 rows
src/mcp/tools/mgl_tools.cpp                     chart.export_midi
include/midigenesis/workspace/experiment_monitor.h, src/workspace/experiment_monitor.cpp
                                                runStatus(), cancelRun() shared by CLI and studio (MG-3635)
src/cli/main.cpp                                experiment status|cancel|resume; controller plans -> lifecycle run
src/cli/revision_cli.cpp                        midigenesis revisions (MG-3632 store CLI)
scripts/experiments/review/morph_stdio.py       chart.experiment runs controller plans from inline observations
tests/mcp/chart_cli_parity.cmake                CLI half (raw bytes to WORK)
tests/mcp/chart_cli_parity_check.cpp            registry half and comparisons
tests/mcp/CMakeLists.txt                        registers mcp.chart_cli_parity
docs/mcp/README.md, tests/resources/generated/mcp/tool-catalog.md, tests/fixtures/mcp/interop/tools.catalog.txt,
tests/ai/boundary/free-text-fields.tsv, tests/cli/studio/audit/coverage-map.json, tests/cli/studio/toolsafety/census.golden.json
                                                tool inventory, boundary list and Studio audit refreshed
```

**Structure Decision**: no new module. The map sits in mg_mcp beside the registry it is checked against; the run
monitor sits in src/workspace so the CLI and the Qt panel share one reader.

## Complexity Tracking

None.
