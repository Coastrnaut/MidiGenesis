# Implementation Plan: A composed song is named after its brief (MG-1399)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small function makes the title from the brief's text. A second one turns a brief into the compose request through the
planner that already reads prompts offline. `midigenesis_ws compose --brief` uses both. The agent tool `compose_draft` names a
preset's song after the preset.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new. No provider is called.

**Constraints**: composing without options keeps every byte. `generate --prompt` keeps its title, because recorded runs
compare its bytes.

**Testing**: command-line test `cli.compose.title_from_brief` (written, run deferred).

**Files**: include/midigenesis/composer/brief.h, src/composer/brief.cpp, src/cli_ws/ws_cli.cpp,
src/mcp/tools/song_workspace_tools.cpp, tests/cli/compose_title_from_brief.cmake.

## Constitution Check

| Rule | Result |
|---|---|
| Zero outbound connections | Pass: the offline planner reads the brief |
| No artist imitation | Pass: the same check as in the composer |
| Recorded outputs change only with a stated version | Pass: the reference study and `generate --prompt` are unchanged |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| First words of the brief | readable, and the same brief always gives the same title | a title written by a model, which needs a provider |
| Mark from the text's hash when cut | two long briefs stay different | a counter, which depends on what was made before |
| Preset name without a brief | the preset is all the user said | "Untitled" for every song |

## Phases

1. Title and request from a brief. 2. Command and tool. 3. Test and guide.
