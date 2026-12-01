# MG-466 Composer journey gate: evidence

Worktree agent run, 2026-12-01, on the branch after merging main (MG-387..391, MG-402..406, MG-447..461). Offline engines
and scripted ledger rows only: no provider object was constructed and no request was sent. The real API check of the
composer journey and listening are owner-pending.

| File | What it shows |
|---|---|
| red-phase.log | the first runs of the gate during development and what they exposed |
| build-release.log | Release build, /W4 /WX |
| build-release-final.log | final incremental Release build |
| ctest-release.log | 189/189: the gate, every MG-447..465 composer suite, the workspace store and ledger suites touched by the new store query, orchestration, UX, governance, docs |
| core-build-release.log, ctest-core-release.log, ctest-core-release-rerun.log | Qt-free core Release: 396/398, the two research-review checks failing because S830..S833 were missing from the Round 3 review inventory (since MG-462); after adding them, 8/8 research checks pass |
| report.json | the gate's own report: six steps, close/reopen fingerprint, mock statement, owner-pending real checks, divergences |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Divergences (also in report.json):
- MG-447 brief to MG-452 plan draft mapping is not wired; the journey saves the brief and drafts with the MG-375
  offline full-song workflow; the brief itself is written and saved through the Brief tab (MG-447 panel).
- MG-451 plan card does not open the plan editor; both are AI composer tabs (MG-465).
- MG-454 approval inbox does not use RunPolicyService::stage; the inbox panel constructs over the reopened song, and the
  draft approval goes through the document's stored-candidate approval.
- Composer panels are AI composer tabs, not separate View-menu commands (keyboard table unchanged).
- Provider ingestion does not yet record the MG-455 rationale or link audit rows to candidates; not exercised.
- Personal profile paths in logs are replaced by <user-profile>.

Code changes made by the gate (both found while building the journey):
- `orchestration/coordinator.h`: the legacy constant `kMaxParallelWorkers` (4) clashed with the MG-373 constant of the
  same name in `parallel_roles.h` (16), so studio code could not use the full-song workflow; renamed
  `kMaxCoordinatorWorkers`; `orchestration_headers_check` now includes both headers.
- `StoreReader::sessionBudgets()` (memory and SQLite stores): the MG-463 cost view could list a budget period only when an
  audit row or renewal named it; stored session budgets are now listed directly.

## Amendment 2026-12-01: composer integration divergences (follow-up)

Follow-up to the divergences above; not a new feature (no spec directory). Each gap is wired with a core check written
first (`followup-20261201/red-phase-core.log`: the new checks do not compile against the previous headers) and the
journey extended to 8 steps (`followup-20261201/report.json`, `ctest-release.log`, `ctest-core-release.log`).

- Resolved: MG-447 brief to MG-452 plan draft. `composer::toPlanBrief` / `planDraftFromBrief` map the brief field by
  field (unset fields keep the plan's values; the brief stays the saved source). "Plan song" in the Brief tab, and a newly
  shown plan editor, open an unsaved plan pre-filled from the brief. Journey step `plan_from_brief_and_card`.
- Resolved: MG-451 plan card opens the MG-452 plan editor. `composer::planDraftFromCard` and the card's "Edit plan"
  action (sections, key, opening tempo and metre, estimated duration; the brief fills the free text and lists).
- Resolved: MG-454 approval inbox stages through MG-458 `RunPolicyService::stage`. `ApprovalInboxActions::stageResult`
  and `ApprovalInboxPanel::stageResult`: the policy version the task keeps decides hold (waits in the inbox) or stage
  (committed on the session draft); `approval_inbox_check` covers both halves of the future-only rule over a draft-branch
  session; the journey shows the guided hold (version 0) and that the held result still waits after reopening.
- Resolved: MG-455 rationale and audit links in the provider result path. `orch::traceStoredResult` records the stated
  summary and findings and links the provider audit row to the candidate record and version; MG-457 variant jobs call it
  (`VariantProduct::auditSeq`). The journey uses a scripted mock provider (`ai::ScriptedModelProvider`) behind
  `ws::PersistentAuditProvider`: one audit row, labelled mock, linked; no real request (`realAuditRows` 0).
- Still divergent: composer panels are AI composer tabs, not View-menu commands; the full draft is still made by the
  MG-375 offline workflow (the plan editor is pre-filled and shown, not started); the future-only "staged" half is shown
  in `approval_inbox_check`, not in the main-branch guided journey; the MG-373 parallel-role path carries no audit
  sequence, so only variant jobs link audit rows.
