# Implementation Plan: A person can edit a kept candidate as a child

**Branch**: `fix/history-damage` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The Kept candidates tab gains "Edit as child", which opens one candidate edit window: a roll over a private copy document
holding the candidate's notes. "Keep as child" passes the window's notes to the candidate flow's existing child keep
(`CandidateFlow::keepEdit`, slot 6's function; this feature adds one refusal to it), whose store checks scope and locks against the parent. The
command line gains `midigenesis_ws candidate edit DIR --id ID --from FILE`, written on the reimport command's write path
(lock, guarded store, write guard) and calling the same function.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio), Qt Core (CLI)
**Primary Dependencies**: orchestration CandidateFlow (keepEdit, list, find, resultOf), gui StudioDocument, LayeredRollWidget,
LayeredRollEditor
**Storage**: the song workspace (the candidate record and its event, written by keepEdit); nothing else
**Testing**: one studio window test (offscreen), one command-line test; planted faults
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: desktop app + command line
**Performance Goals**: opening the window under a second for a 16-bar song (one copy of the notes)
**Constraints**: candidate_record.cpp changes only in CandidateStore::edit (the child is checked against the parent's controllers and other song data and the song's notes; reader II, 2026-12-23); candidate_flow.cpp gains only the keepEdit refusal of a child equal to its parent (corrected 2026-12-23); no MGL change; no provider
**Scale/Scope**: 1 new window class, 1 button in the panel, 1 CLI command, 2 tests

## Constitution Check

| Principle | Check |
|---|---|
| Locks and approvals | child keep checks scope and locks (store rule); applying the child is still the person's Apply |
| Transactional changes | keepEdit keeps on a trial store and saves before returning; a refusal keeps nothing |
| Single workspace service | the window edits a copy document with no workspace; the only write is keepEdit through the song's flow |
| Qt-free core | core stays Qt-free; one function changes (CandidateStore::edit) |
| Offline | no provider |
| Owned files | candidate files of slot 6 changed only as named under Constraints, apply in the panel untouched; the panel gains one button and its handler |

Gate: pass; after design: pass.

## Project Structure

```text
src/gui/candidate_edit_window.h / .cpp   # new: CandidateEditWindow (copy document, roll, Keep as child, status line)
src/gui/candidate_flow_panel.h / .cpp    # "Edit as child" button, enable rule, opens/raises the window
src/cli_ws/ws_cli.cpp                    # `candidate edit` (option table, usage, cmdCandidate)
docs/cli/README.md                       # the command row
tests/cli/studio/audit/coverage-map.json # "midigenesis_ws candidate" row
tests/gui/test_candidate_edit_child.cpp  # backlog.mg_4145.ac01_studio_child, ac02_studio_locks_scope
tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp  # backlog.mg_4145.ac01_command_line_child, ac02_command_line_locks_scope
```

**Structure Decision**: a separate window class keeps the panel change small next to slot 6's apply line.

## Complexity Tracking

None.
