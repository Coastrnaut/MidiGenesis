# Implementation Plan: The program's own texts tell the truth (MG-4283)

**Branch**: `fix/mg-4283-4285-true-messages` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4283-mg-4283-program-texts-tell-the-truth/spec.md`

## Summary

Ten texts are corrected where they are written. No behaviour changes. The new wordings are in [contracts/texts.md](contracts/texts.md).

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CMake scripts with the real commands (`midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`), a real tool call for `edit.apply`, the
offscreen window for the menu, the existing advice check

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI, MCP server and desktop window

**Performance Goals**: unchanged

**Constraints**: the beginnings "exit codes: 0 ok, 2 bad argument" and "warning: SOUND writes nothing" stay; no exit code, no MIDI byte and no
request text for an AI changes; `docs/` stays, except the usage block of `docs/mgl/README.md`

**Scale/Scope**: 12 source files, 5 changed test files, 2 new test files, registrations

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I to III, Qt-free, offline, safe integrations: texts only; "offline" is said only where it holds. PASS
- V, proportionate and honest verification: one check for each text, red first; the old texts as a patch outside the repository. PASS
- VI, no unsupported claims: the purpose of the feature. PASS
- VII, privacy: the consent wording is not touched. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4283-mg-4283-program-texts-tell-the-truth/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md
├── contracts/texts.md
└── checklists/
```

There is no data-model.md: no stored data changes.

### Source Code (repository root)

```text
src/cli/main.cpp                          text 1
src/cli_ws/ws_cli.cpp, src/cli_ws/main.cpp  text 2 (and the comment that says the same)
src/cli_ws/mcp_main.cpp                   text 3
src/ai/provider/resilience.cpp            text 4
src/gui/mainwindow.cpp                    text 5
src/mcp/tools/edit_tools.cpp              text 6
src/mgl/chart_reader.cpp, chart_expand.cpp  text 7
src/cli/mgl_cli.cpp, docs/mgl/README.md   text 8 (a check keeps both equal)
src/workspace/archive_import.cpp, archive_container.cpp  text 9
src/mcp/workspace.cpp                     text 10
tests/core_standalone/workspace_archive_import_check.cpp  changed
tests/cli/exit_codes.cmake, tests/cli/chart_sound_programs.cmake, tests/unit/test_resilience.cpp   changed
tests/cli/ws_usage_truth.cmake, tests/gui/test_transcripts_message.cpp                            new
tests/core_standalone/mcp_late_answer_check.cpp   a mode for the answer of edit.apply (the server is already set up there for MG-4285)
```

**Structure Decision**: each text is changed where it is; no shared table of texts.

## Complexity Tracking

None.
