# Implementation Plan: The program's own texts tell the truth (MG-4283)

**Branch**: `fix/mg-4283-4285-true-messages` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4283-mg-4283-program-texts-tell-the-truth/spec.md`

## Summary

Twenty-two texts are corrected where they are written. No behaviour changes. What the studio's own AI roles are sent stays
as it was; one function keeps two old texts for them, and a check compares every role text. The new wordings are in [contracts/texts.md](contracts/texts.md).

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CMake scripts with the real commands (`midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`), real tool calls, the introduction and
tool list of a real server in both forms of the protocol, the offscreen window for the menu, the existing checks for advice and song batches

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI, MCP server and desktop window

**Performance Goals**: unchanged

**Constraints**: the beginnings "exit codes: 0 ok, 2 bad argument" and "warning: SOUND writes nothing" stay; no exit code, no MIDI byte, no
permission and no request text for an AI changes; a tool description has at most 1,024 bytes; `docs/` stays, except the usage block of
`docs/mgl/README.md`

**Scale/Scope**: 20 source files, 7 changed test files, 4 new test files, registrations, 3 recorded server answers, 1 new list of role texts, 2
recorded tool lists made anew by the program after the build

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I to III, Qt-free, offline, safe integrations: texts only; "offline" is said only where it holds; no grant changes. PASS
- V, proportionate and honest verification: one check for each text, red first; the old texts as a patch outside the repository. PASS
- VI, no unsupported claims: the purpose of the feature. PASS
- VII, privacy: the consent wording is not touched. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4283-mg-4283-program-texts-tell-the-truth/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md  analysis.md
├── contracts/texts.md
└── checklists/
```

There is no data-model.md: no stored data changes.

### Source Code (repository root)

```text
src/cli/main.cpp                          text 1
src/cli_ws/ws_cli.cpp, src/cli_ws/main.cpp  text 2 (and the comment that says the same)
src/cli_ws/mcp_main.cpp                   texts 3 and 20
src/ai/provider/resilience.cpp            text 4
src/gui/mainwindow.cpp                    text 5
src/mcp/tools/edit_tools.cpp              texts 6 and 12
src/mgl/chart_reader.cpp, chart_expand.cpp  text 7
src/cli/mgl_cli.cpp, docs/mgl/README.md   text 8 (a check keeps both equal)
src/workspace/archive_import.cpp, archive_container.cpp  text 9
src/mcp/workspace.cpp                     text 10
src/mcp/tools/song_workspace_tools.cpp    texts 11 and 15
src/mcp/tools/export_tools.cpp            text 12
src/mcp/tools/workspace_tools.cpp         texts 13 and 16
src/mcp/tools/mgl_tools.cpp               text 14
src/mcp/tools/memory_tools.cpp            text 17
src/mcp/protocol/server.cpp               texts 18 and 19
src/mcp/tools/role_tools.cpp              the two old texts for the studio's own roles
src/ai/factory/factory_run.cpp            text 21
src/cli/factory_batch_cli.cpp             text 22
tests/core_standalone/workspace_archive_import_check.cpp, factory_run_check.cpp, tests/cli/factory/test_factory_cli_route.cpp    changed
tests/cli/exit_codes.cmake, tests/cli/chart_sound_programs.cmake, tests/unit/test_resilience.cpp   changed
tests/cli/ws_usage_truth.cmake, tests/gui/test_transcripts_message.cpp, tests/core_standalone/mcp_texts_check.cpp    new
tests/core_standalone/mcp_late_answer_check.cpp   a mode for the answer of edit.apply (the server is already set up there for MG-4285)
tests/core_standalone/role_tool_texts_check.cpp, tests/fixtures/mcp/role-tool-texts.tsv    new: every role text against main
tests/fixtures/mcp/interop/*.expected.jsonl       the introduction, 3 files
tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json   made anew after the build, not by hand
```

**Structure Decision**: each text is changed where it is; no shared table of texts.

## Complexity Tracking

None.
