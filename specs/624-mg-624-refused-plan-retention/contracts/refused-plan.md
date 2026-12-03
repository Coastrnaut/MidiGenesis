# Contract: Refused plan retention (MG-624)

## Core (mg_core, `midigenesis/orchestration/llm_song_plan.h`)
- `receive()` / `run()`: a refused outcome carries `refusedMgl` (extracted MGL of the last reply, or "" when none) and
  stores it before returning (same transaction as the result event). Nothing else changes; no extra send.
- `history()` / `attempt()`: `PlanAttemptView::refusedMgl`, `refusedMglHash`, `refusedMglMissing`, `repairs`.
- `repairRefused(attempt, text, base, actor) -> Result<LlmPlanOutcome>`:
  - errors: `orch.llmplan.not_permitted` (actor not the person), `orch.llmplan.unknown`, `orch.llmplan.not_refused`,
    `orch.llmplan.repair_text` (empty or over 64 KiB), `ws.service.read_only`, `ws.store.*`.
  - returns status `refused` (with new reasons and the edited text) or `proposed` (draft, mgl, provenance
    `personRepaired`). Stored before return. Never contacts a provider.

## Workspace (`backup.h`, `archive.h`)
- `kLocalOnlyDraftsExclusion = "local_only_drafts"`; `localOnlyDraftExclusions()` lists it.
- `BackupRequest::includeLocalOnlyDrafts` (default true). `ArchiveRequest::localDrafts` (default Excluded) maps to it.
- `WorkspaceStore::snapshotInto` accepts the name; SQLite deletes draft blobs referenced by an event's
  `$.localOnlyDraft` and by no checkpoint, in the copy only.

## Studio (`AiSongFlow`, `AiSongFlowPanel`)
- `AiSongFlow::refusedAttempt()` (view of the latest refused attempt, if any); `checkRepair(text)` (local check, no
  storing); `saveRepair(text)` (person repair; on success moves to Review and emits `planReady`).
- Panel button "Show refused plan" (visible when the latest attempt is refused) opens `RefusedPlanDialog`: reasons list
  (code, line:col, message as text), editable plain text, "Check again" (stores and shows the result), "Close".
  Keyboard reachable; accessible names set.

## Harness (`real_validation aisong`)
- `plan.refused_mgl_hash` and `plan.refused_mgl_bytes` in the output when the plan is refused with kept text.
