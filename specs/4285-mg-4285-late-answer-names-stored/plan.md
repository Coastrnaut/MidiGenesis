# Implementation Plan: A late tool answer names what was stored (MG-4285)

**Branch**: `fix/mg-4283-4285-true-messages` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4285-mg-4285-late-answer-names-stored/spec.md`

## Summary

The one place where every tool call passes gets two rules for tools that can store: do not start without time, and send the tool's own answer
when it comes late. `evolve.search` says that the time ended when it found nothing in time.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_mcp and mg_core; no new library

**Storage**: none; candidates live in the session as before

**Testing**: a Qt-free check with the real server and real tool calls; the existing `test_mcp_fuzz` for reading tools

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: MCP server library

**Performance Goals**: one look at the clock more for each storing call

**Constraints**: tool list, descriptions, answer fields and the 10 seconds unchanged; Qt-free

**Scale/Scope**: 2 source files, 1 new test file, 1 registration

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I to III, Qt-free, offline, safe integrations: no connection, no new permission. PASS
- V, proportionate and honest verification: red check first; the fault as a patch outside the repository. PASS
- VI, no unsupported claims: a refusal no longer hides stored work. PASS
- VII, privacy: no new content in answers or in the record of tool calls. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4285-mg-4285-late-answer-names-stored/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md
├── contracts/late-answers.md
└── checklists/
```

There is no data-model.md: no stored data changes.

### Source Code (repository root)

```text
src/mcp/tool_registry.cpp                            the two rules for storing tools
src/mcp/tools/evolution_tools.cpp                    the search that found nothing in time
tests/core_standalone/mcp_late_answer_check.cpp      new
tests/mcp/CMakeLists.txt                             its registration
```

**Structure Decision**: the shared place, not each of the 20 or so storing tools.

## Complexity Tracking

None.
