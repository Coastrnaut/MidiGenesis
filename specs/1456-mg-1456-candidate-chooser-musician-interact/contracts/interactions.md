# Contract: MG-1456 candidate chooser interactions

## Core (mg_core, Qt-free)

`Result<RecoveredPromotion> ApprovalInboxActions::promoteRecovered(const InboxItem& item, const TaskActor& actor)`
- Re-reads the inbox; the item must be in `recovered` (same session and candidate).
- Errors: `orch.inbox.not_permitted` (actor is not the person), `orch.inbox.not_recovered` (item is not a recovered
  candidate), `orch.inbox.gone` (no longer recovered), `ws.*`.
- Effect: one Draft branch `recovered/<task key>` (`-2`, `-3`, ... when taken, case-insensitive) whose head is the
  candidate's version. Nothing else changes.

`Result<StagedRegisterFix> stageRegisterFix(ws::WorkspaceService& service, std::string_view branch, const ws::Actor& actor)`
- Reads the head of `branch`; the plan must be attached.
- Errors: `orch.fix.no_plan`, `orch.fix.no_finding` (no lint.band.sustained_overlap), `orch.fix.no_band` (no try
  clears it), `orch.fix.not_permitted` (actor is not the person), `ws.*` (compile and store errors pass through; the
  branch is created only after a try lints clean and formats, so a compile failure leaves a branch holding only the
  unchanged head version).
- Effect: Draft branch `fix/register-<track>` (suffixes as above) from the head, one mgl_compile version on it.

## GUI (mg_studio)

CandidateBrowserPanel: `setArchive(const orch::ArchiveReport&)`, `archiveRowCount()`, `archiveRowText(int)`,
`auditionArchive(int) -> bool` (button `candidateBrowserAudition` "Audition (Alt+L)"), signal `auditionRequested(QString revision)`; table objectName
`candidateBrowserArchive`. `setSelection(QStringList tracks, int fromBar, int toBar)`, button
`candidateBrowserGenerate` "Generate candidates for the selection (Alt+G)" visible only with 0 stored candidates,
signal `generationRequested(QStringList tracks, int fromBar, int toBar)`.

ApprovalInboxPanel: list `approvalInboxRecovered` under the heading "Recovered after an interruption (not approved;
promote to review)", `recoveredCount()`, `recoveredTexts()`, `selectRecovered(int)`, button `approvalInboxPromote`
"Promote to a branch (Alt+O)", `promoteRecoveredSelected() -> bool`.

## Tests

core.findings.stage_register_fix, gui.candidate_browser.archive_order, gui.candidate_browser.empty_starts_generation,
gui.approval_inbox.recovered_separate.
