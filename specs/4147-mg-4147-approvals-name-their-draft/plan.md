# Implementation Plan: MG-4147 Approvals name the draft they came from, and the version shows it

**Branch**: `fix/mg-4146-4147-authorship` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The two approval paths that accept a stored draft version pass it as the approval's draft source (`ChangeRequest.draftSource`,
which MG-2887 stores and reads back with "edited before approval"). `studio revision show` and `studio history list` print
the draft, the draft's role and model (read from the draft version's record) and edited.

## Technical Context

**Language/Version**: C++20 · **Dependencies**: none new · **Storage**: the song workspace, no schema change · **Testing**:
Qt Test offscreen in `mg_studio_tests` (studio document attached to a workspace folder, candidate decisions panel, studio CLI
in process) · **Constraints**: Qt-free core; no record rewritten; undo and `candidate_record.cpp` untouched; offline.

## Constitution Check

| Principle | Check |
|---|---|
| II Offline, deterministic core | Workspace and CLI code stay Qt-free; read-only additions to two commands. Pass |
| V Proportionate verification | One test per AC on the person's way, each with a planted fault. Pass |
| VII Provenance | The approval names the draft it came from; old approvals show none (never guessed). Pass |
| Studio 2.0 durable composition | Same atomic commit; the draft field is part of the version record. Pass |

## Design

1. `DocumentBridge::commitEnvelope(..., hook, draftSource = nullopt)` (include/midigenesis/workspace/document_bridge.h,
   src/workspace/document_bridge.cpp) passes `req.draftSource`; `acceptPartial` sets `req.draftSource = candidate`.
2. `ws::acceptStoredCandidate` (src/workspace/workbench_bridge.cpp) passes `revision` as the draft source.
3. `studio revision show` and `studio history list` (src/cli/studio/studio_branch.cpp): one helper adds `draft`
   {`revision`, `hash`}, `draft_role`, `draft_model` (when the draft names a provider model) and `edited` for a version whose
   metadata names a draft; the output schemas list the fields.

## Project Structure

```text
include/midigenesis/workspace/document_bridge.h   src/workspace/document_bridge.cpp   src/workspace/workbench_bridge.cpp
src/cli/studio/studio_branch.cpp                  tests/gui/test_mg4147_approval_draft.cpp   tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
