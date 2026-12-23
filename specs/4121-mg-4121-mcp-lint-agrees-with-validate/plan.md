# Implementation Plan: MCP lint agrees with validate; the merge grant is checked once

**Branch**: `fix/check-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4121-mg-4121-mcp-lint-agrees-with-validate/spec.md`

## Summary

`mgl.lint` runs the same plan check as `mgl.validate` once (it replaces lint's own engine run). It adds that check's
errors as findings, one finding per code, line and column. It answers not ok when the check has errors. `midigenesis_ws_mcp`
refuses a second `--grant-merge`. Tests go through the MCP tool registry (Qt-free) and through the real server launch.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows, GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: mg_core (MGL loader, plan check, lint), mg_mcp (tool registry); the launch test uses Qt 6 Test
and the workspace store (Qt6::Sql through mg_workspace_qt).

**Storage**: N/A (the launch test edits a temporary workspace database to mark a branch archived)

**Testing**: CTest. Qt-free check program `mgl_lint_validate_check` (mg_core_tests, links mg_mcp) and the existing Qt test
`grant_merge_branch` (mg_qt_tests).

**Target Platform**: Windows x64 of record; Linux and macOS CI.

**Project Type**: library + MCP server tool + command-line launcher.

**Performance Goals**: no more than one strict compile per lint call (as today).

**Constraints**: no new diagnostic codes, no schema change, MGL grammar unchanged, `mg_core` stays Qt-free; files on the
do-not-touch list are not edited.

**Scale/Scope**: 2 product files (src/mcp/tools/mgl_tools.cpp, src/cli_ws/mcp_main.cpp), 1 new check, 1 extended test,
docs/mcp/README.md (one sentence on lint).

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only, no new language | pass |
| II Local-first, deterministic core | read-only tool; at most one strict compile per call as today; mg_core unchanged | pass |
| III Modular engines, safe integrations | MCP tool stays read-only; the merge grant gets stricter, never looser | pass |
| IV MIDI correctness | no MIDI output change | pass |
| V Proportionate, honest verification | focused tests on the user's way, each with a planted fault; nothing claimed as run before the shared build | pass |
| VI Honest quality claims | lint no longer says ok for a plan validate refuses | pass |
| VII Provenance, privacy, licence | no data leaves the process; no new inputs | pass |

Re-checked after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4121-mg-4121-mcp-lint-agrees-with-validate/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/lint-answer.md
└── tasks.md
```

### Source Code (repository root)

```text
src/mcp/tools/mgl_tools.cpp                       # runLint: one checkPlan, its errors as findings
src/cli_ws/mcp_main.cpp                           # second --grant-merge refused
tests/core_standalone/mgl_lint_validate_check.cpp # new: AC-1..AC-3 through the MCP tool registry
tests/mcp/CMakeLists.txt                          # registers the new check after the MG-1710 check
tests/mcp/grant_merge_branch_test.cpp             # archived branch, option twice (AC-4)
docs/mcp/README.md                                # mgl.lint: reports validate's errors
```

None of the edited files is on the fault brief's do-not-touch list (revision_arms, merge_action, candidate_record,
candidate_flow, service, ai_connection, song_session_workspace, src/ai/factory, the usage reader).

**Structure Decision**: fix in the MCP handler, not in `lintPlan`. The plan check runs in the handler already for the
engine stage, and the command-line and studio paths validate before they lint (re-check note), so the core lint keeps
its contract.

## Complexity Tracking

None.
