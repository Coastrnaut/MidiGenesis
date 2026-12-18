# Implementation Plan: Interface index with unsupported list (MG-3694)

**Branch**: `feat/mg-3694-interface-index` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3694-mg-3694-interface-index/spec.md`

## Summary

A new `mg_repo_check interface-index` subcommand joins the existing interface registries (the committed studio action
audit, the CLI-GUI parity map, the chart CLI/MCP parity map captured from its program, the mg.match/1 matcher registry
and the schema-id literals of src/ and include/) with a small hand-edited ownership map and the ledger, and writes or
checks one generated JSON index. A cmake driver captures the chart parity map and runs the check; two CTest entries
(live check, planted self-test) join the gate's governance product guards.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 4.x script mode for the driver
**Primary Dependencies**: mg_core (Json, Result, midi::matcherOf/modeName), mg_ledger_lib (already linked by mg_repo_check)
**Storage**: files only: inputs under the repository and the driver's WORK folder; one committed output JSON
**Testing**: CTest `governance.interface_index`, `governance.interface_index_selftest`; `mcp.chart_cli_parity` stays green
**Target Platform**: Windows x64 of record; Linux and macOS compile the same code
**Project Type**: repository check tool (tools/repo_check)
**Performance Goals**: live check under 60 s (each spec.md read once, code spans indexed once)
**Constraints**: offline, no Qt, no new scanner beyond the schema-id literal scan (no other schema registry exists), gate.cmake untouched, docs count unchanged (JSON output)
**Scale/Scope**: about 850 rows (112 legacy commands, 165 studio commands, about 100 MCP tools, 146 IA items, about 325 schema ids, 3 matcher modes, a few mcp-route rows)

## Constitution Check

- I Native toolchains: C++ and CMake only; no Python added. PASS
- II Local-first, offline, deterministic: reads files, sorted output, no network. PASS
- III Modular engines: the check lives in tools/; mg_core gains nothing; no Qt. PASS
- IV MIDI correctness: not affected. PASS
- V Proportionate verification: one live check plus planted self-test with six planted defects. PASS
- VI Honest claims: owner_source records how each owner was found; unresolved owners fail rather than guess. PASS
- VII Provenance/privacy: no private data read (no MidiGenesis-tmp/-out, holdout never walked). PASS

## Project Structure

### Documentation (this feature)

```text
specs/3694-mg-3694-interface-index/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/interface-index.md     # the subcommand, the index file and the map
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/interface_index.cpp        # new subcommand (generate, check, self-test)
tools/repo_check/repo_check.cpp / CMakeLists.txt   # registration (pattern of the existing checks)
tests/mcp/chart_cli_parity_check.cpp               # new `--print-json OUT` mode
tests/governance/interface_index/interface_index.cmake  # driver: capture parity JSON, run the check
tests/governance/interface_index/map.json          # hand-edited ownership map
tests/governance/CMakeLists.txt or tests/mcp/CMakeLists.txt  # the two CTest entries
tests/gate_scope.cmake                             # names in MG_GATE_GOVERNANCE
tests/resources/generated/reference/interfaces/interface-index.json  # generated output
```

**Structure Decision**: follow the studio action audit (MG-694): a cmake driver captures program output into WORK and
the repo check reads files only.

## Complexity Tracking

No constitution violation.
