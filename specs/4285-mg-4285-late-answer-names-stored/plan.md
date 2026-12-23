# Implementation Plan: A late tool answer names what was stored (MG-4285)

**Branch**: `fix/mg-4283-4285-true-messages` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4285-mg-4285-late-answer-names-stored/spec.md`

## Summary

The one place where every tool call passes gets three rules for tools that can store: do not start without time; send the tool's own answer when
it comes late; and when the answer is lost, compare what is stored now with what was stored before the call, and name the difference.
`evolve.search` says that the time ended when it found nothing in time. A stored merge that cannot be read back names its version itself.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_mcp and mg_core; no new library

**Storage**: none new; candidates live in the session and versions in the song workspace as before

**Testing**: a Qt-free check with the real server and real tool calls, a song workspace in memory for `song.merge` and `song.propose`; the
existing `test_mcp_fuzz` for reading tools

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: MCP server library

**Performance Goals**: for each storing call one look at the clock and one list of ids and branches more; the versions are read only when an
answer was lost

**Constraints**: tool list, answer fields, the 10 seconds and the 256 KiB unchanged; Qt-free

**Scale/Scope**: 4 source files, 1 header, 1 new test file, 3 registrations

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I to III, Qt-free, offline, safe integrations: no connection, no new permission. PASS
- V, proportionate and honest verification: red check first; the faults as patches outside the repository. PASS
- VI, no unsupported claims: a refusal no longer hides stored work, and says so when it does not know. PASS
- VII, privacy: a branch name can now be in a refusal. `song.info` already gives the same names to the same client. No other new content, and
  nothing new in the record of tool calls. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4285-mg-4285-late-answer-names-stored/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md  analysis.md
├── contracts/late-answers.md
└── checklists/
```

There is no data-model.md: no stored data changes.

### Source Code (repository root)

```text
src/mcp/tool_registry.cpp                            the three rules for storing tools
include/midigenesis/mcp/workspace.h, src/mcp/workspace.cpp   the list of open sessions
src/mcp/tools/evolution_tools.cpp                    the search that found nothing in time
src/mcp/tools/song_workspace_tools.cpp               a stored merge that cannot be read back
tests/core_standalone/mcp_late_answer_check.cpp      new
tests/mcp/CMakeLists.txt                             its registrations
```

**Structure Decision**: the shared place, not each of the 24 storing tools.

## Complexity Tracking

None.
