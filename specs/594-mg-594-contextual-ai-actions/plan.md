# Implementation Plan: MG-594 Contextual AI actions

**Branch**: `594-mg-594-contextual-ai-actions` (worktree branch `worktree-agent-a04dd2e31acd58331`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free action service in `mg_core` (`include/midigenesis/orchestration/contextual_actions.h`,
`src/orchestration/contextual_actions.cpp`) turns an editor context into one of three actions (regenerate, vary,
revise) on one of three targets (selection, section, track), previews it read-only and, on the person's explicit
create, stores the request and produces approvable candidates through the existing engines:

- target resolution with the MG-453 region model (bars, tracks, chosen notes); locked tracks are excluded and named;
- preview: offline alternatives computed in memory exactly as the engines will compute them (MG-457
  `nativeVariantGenerator` = MG-113 selective regeneration, MG-456 `nativeCorrectionPatch`), each checked with MG-362;
  provider route: the MG-453 minimized payload (bytes, size, SHA-256) and the scope text; a digest binds the preview to
  the branch head and the canonical request;
- create (person only): recompute and compare the digest (`ctx.stale`), save the MG-453 region instruction, create one
  guided MG-359 session with one task over the target region, append `context.action`, move the task to running
  (system), then produce results: offline regenerate/vary through an MG-457 `VariantJobService` job (count 1 or 1..8),
  offline revise through the MG-456 native operation and `storeIngestedCandidate`, provider route through the host's
  `ContextProviderSeam` after a `context.dispatch` record and `markDispatchIntent`; every result is ingested/checked
  (MG-362 scope and locks, chosen-note rule) and stored as an MG-363 candidate; the first stored candidate is staged
  through MG-454 `ApprovalInboxActions::stageResult` (guided: held, waits in the inbox); otherwise the task fails;
  exactly one `context.result` is appended;
- listing from records only: interrupted (no dispatch, no result), uncertain (dispatch, no result), stored, refused,
  failed.

Qt host (`src/gui/context_ai_actions.{h,cpp}`, `src/gui/context_action_dialog.{h,cpp}`): `ContextAiActions` installs an
event filter on the layered roll, the classic roll and both arrangement timelines (QEvent::ContextMenu, so right click,
the Menu key and Shift+F10 work without touching the editors' paint or input code), builds the AI context menu with
disabled entries that say why, and owns an "AI actions" toolbar (Regenerate, Vary, Revise with shortcuts) acting on the
focused editor. `ContextActionDialog` shows the preview, lets the person set count, typed edit, words and route, and
creates the candidates; it never applies to the song. The provider seam is set by the host (MG-590 chain); without one
the provider route says "unavailable" and offers offline. Installation is one call from `MainWindow` (no header change)
so the MG-584 information architecture can move the toolbar.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-453 (`RegionInstruction`, `resolveInstruction`, `instructionPayload`,
`checkInstructionPatch`, `saveRegionInstruction`), MG-456 (`nativeCorrectionPatch`), MG-457 (`VariantJobService`,
`nativeVariantGenerator`, `VariantWork`), MG-113 (via the native generator), MG-362 (`checkNotePatch`,
`ingestRoleResultJson`, `notePatchHash`), MG-363 (`storeIngestedCandidate`, `loadCandidate`), MG-359 (`SessionService`,
`TaskGraph`), MG-454 (`ApprovalInboxActions::stageResult`, `buildApprovalInbox`), `sha256Hex`.

**Storage**: events `context.action`, `context.dispatch`, `context.result` (subject: workspace id) plus the records of
the reused engines; no migration.

**Testing**: `core.contextual_actions` (Qt-free, memory store, every preset): target table (selection across tracks,
section, track, nothing selected, all locked, locked excluded); preview writes nothing and equals the stored result;
regenerate/vary/revise offline create candidates that wait in the inbox with main unchanged; approving equals the
preview; stale refusal; agent refusal; read-only refusal; no-change refusal; provider route unavailable without a seam
(nothing stored); scripted mock seam (labelled mock): dispatch record before the call, accepted reply stored, reply
outside the region refused, seam failure recorded failed; interrupted/uncertain listing after a simulated crash; locked
notes never change. `test_context_ai_actions` (offscreen): menus on all three editor kinds via ContextMenu events with
keyboard reason, disabled entries with reasons, toolbar actions with shortcuts and accessible names, the dialog
preview-then-create path, main unchanged and one inbox item.

**Target Platform**: Windows x64. **Performance**: preview of one action computes at most 8 regenerations of the target
(no timing claims). **Constraints**: core Qt/network-free; no real provider calls; editors' paint path untouched.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass. |
| II/III Core offline; provider calls only through the host's transport chain | Pass: the core calls a seam; nothing connects. |
| IV Locks fail closed | Pass: locked tracks excluded; MG-362 checks every result. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest quality | Pass: counts only, no quality claims; mocks labelled mock. |
| VII Minimized payload | Pass: MG-453 payload, in-scope notes only. |
| Studio 2.0 (single workspace, save before request, approvals, no auto-resend) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/contextual_actions.h   (new)
src/orchestration/contextual_actions.cpp                 (new)
src/gui/context_ai_actions.{h,cpp}                       (new)
src/gui/context_action_dialog.{h,cpp}                    (new)
src/gui/mainwindow.cpp                                   (one install call)
tests/core_standalone/contextual_actions_check.cpp       (new)
tests/gui/test_context_ai_actions.cpp                    (new, globbed)
tests/round4_ai_flow.cmake                               (new; included from tests/CMakeLists.txt)
docs/round4/research/contextual-ai-actions.md            (new)
```

## Divergence note

MG-593 (predecessor) and MG-590 (fallback) are built in parallel. This feature uses a provider seam; the host leaves it
unset until the MG-590 chain is merged, so the provider route is reported unavailable and the offline route is offered.
