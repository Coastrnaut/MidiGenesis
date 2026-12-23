# Implementation Plan: One validation result on the command line and over MCP, and paging that shows each bar once (MG-2369)

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2369-mg-2369-extends-mg-201-mcp-end-to-end/spec.md`

## Summary

AC-1: the command line `mgl validate --json` writes its diagnostics with a validate-only writer that has the MCP shape
(`path`, `line`, `column` always) and caps the list at 100 with the shared `boundDiagnostics`; the other commands keep
their writer. AC-2 is already true of the pagers; a new check proves it at every limit and over bar windows, and catches
two planted pagers. AC-3 is cited only.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (MGL), mg_mcp (tools, in-process registry) for the check; the `midigenesis` CLI

**Storage**: temporary folder for the generated source and the check's CLI outputs

**Testing**: CTest; program `validate_page_parity_check` in mg_core_tests; tests `backlog.r8_096.ac01`, `backlog.r8_096.ac02`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with CLI and MCP servers

**Performance Goals**: the ac01 run starts the CLI once per source (about 62 processes, sequential, under 60 s)

**Constraints**: Qt-free check; MCP result, schema and goldens unchanged; stderr and exit codes unchanged

**Scale/Scope**: 1 source file changed (src/cli/mgl_cli.cpp), 1 test program added

## Constitution Check

- I. Native toolchains: plain C++; process starts use the existing platform helper. PASS
- II. Offline deterministic core: mg_core untouched in behaviour; CLI output only gains fields. PASS
- III. Safe integrations: no provider, no network; the CLI and the tools are local. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: two focused tests with planted faults, plus the CLI mgl suites. PASS
- VI. Honest claims: compared sources are counted; skipped ones are named. PASS
- VII. Privacy: nothing logged beyond file names of the corpus. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2369-mg-2369-extends-mg-201-mcp-end-to-end/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/validate-json.md
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/mgl_cli.cpp                        # validateDiagnosticsJson (MCP shape, bounded) for validate --json
tests/mcp/validate_page_parity_check.cpp   # new: modes validate CLI CORPUS EXAMPLES WORK, paging
tests/mcp/CMakeLists.txt                   # registers backlog.r8_096.ac01 and backlog.r8_096.ac02
```

**Structure Decision**: the change stays in the command line, the only side that differs from a published schema.
src/cli/mgl_cli.cpp is shared with the MGL group (slot 6); the change is one new function and one call site.

## Complexity Tracking

No violations.
