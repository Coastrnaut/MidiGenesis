# Implementation Plan: Plan edits over MCP say what a lock left out and how to go on

**Branch**: `feat/g18-audit-faults-3` (MG-5352) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

Keep the transaction's list of left-out notes with the candidate or proposal, and let one function put it into each answer. Let one function make the text of a
refused transaction, with its advice.

## Technical Context

C++20 in the MCP library (no Qt, no network). No new dependency. Testing: test_mcp_edit (new cases for six
tools), the other test_mcp_* programs and the MCP catalogue checks (nothing else may change).

## Constitution Check

Principles I to VII: pass (offline; core untouched; locks as strong as before; tests first; no result is claimed before a log shows it; the answers name tracks, bars
and pitches of the song that the assistant edits anyway; no new dependency or licence). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `include/midigenesis/mcp/workspace.h`, `src/mcp/workspace.cpp` | `Candidate` and `SongProposal` keep `droppedNotes` |
| FR-001 to FR-003 | `src/mcp/tools/tool_support.h` | `noteDroppedNotes` and `withDroppedNotes`, as for engine swaps |
| FR-001 | the tools' files in `src/mcp/tools/` | call them |
| FR-004, FR-005 | `src/mcp/workspace.cpp` | `transactionRefusal(diagnostics)`; used in the five places that made this text |
| FR-005 | `src/mcp/tools/harmony_tools.cpp` | the refusal of a locked bar before any edit ends with the same sentence |
| FR-005 | `src/mcp/workspace.cpp`, `src/mcp/tools/` | `lockRefusal(message)`: the same sentence after the message of `checkLocksBeforeSaving` (`locks.refused`), wherever a tool passes it on |
| FR-006 | none | |

## Project Structure

`specs/5352-mg-5352-mcp-plan-edits-name-locks/` (spec, plan, research, contracts/left-out-notes.md, quickstart, tasks, checklists); the files above;
`tests/unit/test_mcp_edit.cpp`, `tests/ai/boundary/free-text-fields.tsv`; `docs/mcp/README.md`. Goldens that change: `tests/fixtures/mcp/interop/tools.catalog.txt` and
`tests/cli/studio/toolsafety/census.golden.json` (the hashes of the eight tools). No data-model.md: nothing is stored on disk.
