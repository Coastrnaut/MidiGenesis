# Implementation Plan: Approval inbox offers a replacement preview for a stale candidate

**Branch**: `feat/g-candidate-chooser` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The inbox action `previewReplacement` re-reads the selected stale candidate from durable records and asks the MG-365
rebase to replay it on the head of the session's branch. The rebase either stores a replacement candidate of the same
task with a `candidate.rebased` record, or records a `candidate.conflict` with its reasons; both are idempotent per
candidate and version. The inbox lists the original as stale with "replaced by" and the replacement with "replaces".
The panel gets a "Preview replacement (Alt+P)" button for the selected stale patch.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the panel only

**Primary Dependencies**: MG-454 approval inbox, MG-365 `rebaseCandidate` and its outcome records, MG-363 candidate store;
no Song Workspace Service contract changes

**Storage**: existing candidate blobs, versions and `candidate.rebased` / `candidate.conflict` events

**Testing**: `gui.approval_inbox.replacement_preview` (offscreen QTest slot of tests/gui/test_approval_inbox_panel.cpp);
`core.approval_inbox` re-run as the regression of the inbox listing

**Target Platform**: Windows, Linux, macOS

**Project Type**: desktop application

**Performance Goals**: one rebase per request; listing reads the outcome events once per waiting task

**Constraints**: core stays Qt-free; only the person asks; no provider is contacted; no SWS contract change

**Scale/Scope**: one core action, one additive helper, two InboxItem fields, one button, one test slot

## Constitution Check

- I: core in mg_core without Qt; the panel in mg_gui. Pass.
- II: offline and deterministic; no network. Pass.
- III: writes only through the candidate store and the rebase's event records. Pass.
- IV/VI: the replacement carries exactly the original's note patch, rechecked on the new version; nothing is claimed
  about quality. Pass.
- VII: records hold hashes, ids and reasons only. Pass.
- Studio 2.0 human control: only the person asks, the replacement still waits for approval; locks are honoured. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/orchestration/approval_inbox.h, src/orchestration/approval_inbox.cpp   # action, fields, listing
include/midigenesis/orchestration/conflict_resolution.h, src/orchestration/conflict_resolution.cpp  # rebasedPairs
src/gui/approval_inbox_panel.h, src/gui/approval_inbox_panel.cpp                           # button, Alt+P, status
tests/gui/test_approval_inbox_panel.cpp                                                    # slot replacementPreview
tests/qt/CMakeLists.txt                                                                    # ctest alias
```

**Structure Decision**: extend the existing inbox files; the rebase stays the one place that replays a candidate.

## Complexity Tracking

No violation.
