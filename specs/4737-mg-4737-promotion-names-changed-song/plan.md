# Implementation Plan: A promotion names what changed in the song since the draft (MG-4737)

**Branch**: `feat/mg-4736-4737-lost-changes` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free finding, `ChangedSinceDraft`, is worked out from the prepared merge: parts over changed chords (MG-1240), parts over another
key or metre (MG-3050), changes of the plan (new) and newer notes that would go (new). `stagePromotion` puts it on the staged promotion, so
the shared action's report, the command lines, MCP and three window routes have it from one place. Run controls reads it before its question and
again from the promotion itself; the promotion takes only the versions the question was about. One function writes the sentences for reports; one writes the translatable, shortened form for the window.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `stageMerge`, `stagePromotion`, `harmonicInterference`, `staleParts`,
`runMergeAction`, `promoteDraft` | **Storage**: none new; reads stored versions | **Testing**: CTest: Qt-free checks through the MCP server and
the studio command table, Qt tests through `mg::wscli::run` and the offscreen window | **Target Platform**: Windows x64 first; no platform code
| **Project Type**: core library, command lines, MCP server and desktop window | **Performance Goals**: at most 50 older versions read, and
none when the result has every note of the song | **Constraints**: advice only; merge reports, src/mcp/resources.cpp and the guides unchanged | **Scale/Scope**: 8 routes

## Constitution Check

- I Platforms: plain C++20 and Qt. PASS.
- II Qt-free core: the finding and its sentences are in mg_core; only the window's form uses Qt. PASS.
- III Offline and consent: only stored versions are read. PASS.
- V Honest verification: every route is tested on its own, with its report taken out as the planted fault. PASS.
- Workspace: one commit path, unchanged; no finding refuses a promotion; Run controls refuses only versions that the person was not asked about. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/older_version.h      # newer notes that go
src/workspace/older_version.cpp
include/midigenesis/workspace/changed_since_draft.h # ChangedSinceDraft, its sentences and its report fields
src/workspace/changed_since_draft.cpp
src/workspace/candidate_promotion.cpp              # stagePromotion fills StagedPromotion::changed
src/workspace/selective_merge.cpp                  # the plan's comparison value is shared, not copied
src/workspace/merge_action.cpp                     # promotion reports carry the fields
src/orchestration/collaborative_mode.cpp           # promoteDraft reports it; draftChanges reads it before the question
src/cli_ws/ws_cli.cpp                              # text output of `promote`
src/cli/studio/studio_branch.cpp                   # output schema of `branch promote`
src/mcp/tools/song_workspace_tools.cpp             # output schema of song.promote
src/gui/promotion_notice.{h,cpp}                   # the window's sentences
src/gui/{mainwindow,compare_dock,candidate_decisions_panel,studio_shell,session_controls_bar}.cpp
tests/core_standalone/, tests/workspace_qt/, tests/gui/ # one check per route
```

**Structure Decision**: the finding belongs to the prepared promotion, because every route but Run controls already makes one.
