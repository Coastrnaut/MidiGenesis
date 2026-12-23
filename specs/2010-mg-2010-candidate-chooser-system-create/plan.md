# Implementation Plan: MG-2010 Re-preview waiting work after an equivalent head move (CAP-0435)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `include/midigenesis/orchestration/approval_inbox.h` / `src/orchestration/approval_inbox.cpp`:

1. **Mark** (pure read): `InboxItem` gains `bool equivalentHead = false;`. In `buildApprovalInbox`, where `it.stale` is set (approval_inbox.cpp, the patch-item loop that already reads `song.snapshotAt(c.record.baseRevision.str())`), set `it.equivalentHead = it.stale && baseSnap.revision.envelopeHash == head.revision.envelopeHash` (whole stored content: score, plan, constraints, locks, per the envelope's content hash). `InboxItem::text()` adds "the song is back to the version this was prepared on; it will be re-checked" instead of the stale refusal sentence when set.
2. **Re-preview** (system action): `ApprovalInboxActions::repreviewEquivalent() -> Result<std::vector<ReplacementPreview>>`. It rebuilds the inbox, and for every Patch item with `equivalentHead && replacedBy.empty()` runs the same re-check as `previewReplacement` (`rebaseCandidate` of `include/midigenesis/orchestration/conflict_resolution.h` with the item's `IngestScope` and `ReadSet{}` on the session branch head). The body of `previewReplacement` after its actor and stale checks moves into one private helper used by both, so the person path (MG-1454) and the system path stay one rule. Actor: `TaskActorKind::System`; it decides nothing and approves nothing.
3. **Idempotent**: `rebaseCandidate` records are idempotent per (record, checked version) (MG-365); items with `replacedBy` set are skipped, so a repeat run stores nothing.

Both paths of the acceptance are head moves through the workspace service: `DocumentBridge::undo()` (ChangeKind::Undo) after an edit, and `restoreVersion` (`include/midigenesis/workspace/revision_restore.h`) of the base version. Each makes a new revision (no ABA) whose envelope hash equals the base's.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core orchestration, workspace · **Storage**: rebased candidates and rebase records (existing MG-365 records) · **Testing**: CTest driver · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library · **Performance Goals**: one extra snapshot compare per item (the base snapshot is already read) · **Constraints**: inbox build stays read-only; no provider; person-only approval · **Scale/Scope**: inbox sizes as today

## Constitution Check

I PASS · II deterministic PASS · III no provider, no resend PASS · IV stored records read unchanged; new field is in-memory only PASS · V one test, planted fault PASS · VI no metrics PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/2010-mg-2010-candidate-chooser-system-create/ plan.md research.md data-model.md quickstart.md contracts/repreview.md tasks.md
include/midigenesis/orchestration/approval_inbox.h
src/orchestration/approval_inbox.cpp
tests/core_standalone/repreview_equivalent_check.cpp
tests/composer_review.cmake        # backlog.cap_0435.ac01_re_preview_safe_work_after_equivalen
```

## Complexity Tracking

None. Split: MG-2010 part 2 (studio window slot) calls `repreviewEquivalent` after each inbox refresh in src/gui/approval_inbox_panel.cpp.
