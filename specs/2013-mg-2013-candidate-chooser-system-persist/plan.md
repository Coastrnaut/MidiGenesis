# Implementation Plan: MG-2013 Waiting candidates survive unrelated edits; CLI and studio decide alike (CAP-0438)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

**AC-1 (part 1, core, about 1.5 h)** - `ApprovalInboxActions::rebaseWaiting() -> Result<std::vector<ReplacementPreview>>` in include/midigenesis/orchestration/approval_inbox.h / src/orchestration/approval_inbox.cpp. It rebuilds the inbox and, for every Patch item with `stale && replacedBy.empty()`, runs the shared re-check helper that MG-2010 extracts from `previewReplacement` (one rule for the person's replacement preview, MG-2010's equivalent-head pass and this pass). The helper calls `rebaseCandidate` (include/midigenesis/orchestration/conflict_resolution.h), whose `conflictsBetween` already decides relatedness: (track, bar) write cells, shared stable ids, MG-364 read reasons (harmony, locks, constraints, plan) and track lookups. An edit in another bar of the same track has no shared cell and no shared id, so it rebases (FR-001). MG-2010's `repreviewEquivalent()` becomes `rebaseWaiting()` restricted to `equivalentHead`; if MG-2010 has not landed, this feature extracts the helper itself (same T004 as MG-2010). Outcomes are MG-365 records, idempotent per (record, checked version). Actor `TaskActorKind::System`; it decides and approves nothing.

**AC-2 (part 2, CLI, about 2.5 h; proposed split MG-2013 part 2)** - `midigenesis_ws promote` (src/cli_ws/ws_cli.cpp, `cmdMergeOrPromote`, option table at the `"promote"` entry) gains `--part` (alone = the whole candidate through part acceptance, as src/gui/compare_dock.cpp:376 does), `--tracks N[,N...]`, `--bars FROM-TO` (parsed with `ws::parseMergeBars`), `--chords`, `--sections` and, for apply, `--preview-hash HASH`. With any of them, the command builds `orch::AcceptanceSelection{tracks, fromBar, toBar, chords, sections}` and calls `orch::previewSelection(service, into, candidate, hash, selection)` (include/midigenesis/orchestration/selective_acceptance.h); without `--apply` it prints the preview (hash, summary, problems) and writes nothing; with `--apply --base TOKEN --preview-hash H` it attaches a person `DocumentBridge` on the target (as `cmdMergeOrPromote` does for promote) and calls `orch::acceptSelection(person, preview, H, label)` with label default "accept part of candidate", the label src/gui/candidate_decisions_panel.cpp uses. Without these options the command runs `ws::runMergeAction` exactly as today. The stored version and the approve decision (mg.partial/1 rationale) are then the same records the studio panel writes, which the studio history already shows (FR-005).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core orchestration (conflict resolution, approval inbox, selective acceptance), mg_ws_cli · **Storage**: existing MG-365 rebase records and MG-508 decisions; nothing new · **Testing**: CTest core driver (AC-1), Qt test linking mg_ws_cli run offscreen (AC-2) · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library + CLI · **Performance Goals**: as today · **Constraints**: no provider; system never approves; CLI preview writes nothing; old projects replay unchanged · **Scale/Scope**: inbox and single candidates

## Constitution Check

I PASS · II deterministic PASS · III no provider, no resend PASS · IV stored records and the CLI without new options unchanged PASS · V tests with planted faults PASS · VI no metrics PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/2013-mg-2013-candidate-chooser-system-persist/ plan.md research.md data-model.md quickstart.md contracts/rebase-waiting.md contracts/cli-selection.md tasks.md
include/midigenesis/orchestration/approval_inbox.h
src/orchestration/approval_inbox.cpp
tests/core_standalone/rebase_unrelated_check.cpp     # orchestration.candidate_rebase_unrelated (tests/composer_review.cmake)
src/cli_ws/ws_cli.cpp
tests/workspace_qt/test_ws_cli_selection.cpp          # candidate.cli_gui_parity (tests/workspace_cli.cmake)
```

## Complexity Tracking

Over 3 h in total: split proposed (AC-1 here, AC-2 as MG-2013 part 2, MCP `song.promote` selection as part 3). The studio inbox calling `rebaseWaiting` after refresh is a studio-window split (src/gui/approval_inbox_panel.cpp).
