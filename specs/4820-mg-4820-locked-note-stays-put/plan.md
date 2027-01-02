# Implementation Plan: A locked note stays in its track

**Branch**: `feat/unlanded-u7` (first `feat/mg-4818-song-data-kept`) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Look for a locked note in the counterpart of its own track, say where it would go, and name dropped words in the two compile ways that
kept silent.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang). **Dependencies**: none new. **Storage**: unchanged. **Testing**: CTest programs.
**Platforms**: Windows, Linux, macOS. **Performance**: one lookup table per track that has a locked note, not one for the song.
**Constraints**: mg_core stays Qt-free; no change to stored bytes. **Scale**: 4 tests.

## Constitution Check

Local rule in the Qt-free core, no network, no new storage, no new tool. Passes before and after design.

## Structure

- `src/orchestration/state.cpp`: `lockViolations` uses `counterpart` for notes, as it does for tracks (FR-001, FR-003).
- `src/orchestration/lock_check.cpp`: `movedNote` for the refusal and for `lockKeyInWords` (FR-002).
- `src/workspace/lock_rule.cpp`: `inWords` adds these words to the service's refusals, also when going back (FR-002).
- `src/midi/lyric_marks.cpp`: `droppedWordsText` takes what still has the words (FR-004).
- `src/cli/mgl_cli.cpp`, `src/mcp/tools/authoring_tools.cpp`, `src/mcp/tools/tool_support.h`: name them (FR-004).

## Complexity Tracking

None.
