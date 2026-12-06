# Research: MG-893

## R1 What the studio window's bundle sets
- Decision: the option sets only `BundleOptions.originalityScreen = true` with no screen sources (outcome
  `not_screened`), as src/gui/mainwindow.cpp (MG-669) does; the compose request is not recorded (a workspace revision
  stores none, MG-732 R2).
- Evidence: the MG-732 golden probe found exactly `manifest.json,originality_screen.json` differing with default options.
- Alternatives: a `--references FILE` for screen sources (rejected: the window has no reference picker; the separate
  `studio screen` command already screens against references).

## R2 Seam or divergence removed
- Decision: `export` becomes a seam (entry point exporter::exportBundle with the window's options): golden case compares
  every bundle file, the existing script export.jsonl passes the option, the two IA bundle items become seam.
- Alternatives: delete the divergent entry with a reason (rejected: weaker; FR-003 prefers a tested seam).
- The other IA items with command export (assistant, production MIDI, preview, evaluation) stay divergent: other code.

## R3 Where the audit disagreement reason lives
- Decision: optional `audit_reason` on the parity map IA entry; defect kind `audit` when a disagreeing row has none or an
  agreeing row has one (stale). Two planted maps (`audit` missing, `audit` stale).
- Alternatives: reasons in the audit map (rejected: MG-694 keeps its own input and its reasons are coverage reasons).

## R4 Row-by-row verdict (11 rows)
- 10 rows (actionCandidateDecisions, actionCompose, actionComposeWithAi, actionMakeVariations, actionRedo,
  actionRegenerate, actionUndo, CompositionWizard, QuickStartWizard, QMessageBox:Remove candidates): the audit measures
  whether a headless command does the same user job (task coverage); the parity map shows the code differs. Both are
  right; kept with a reason each.
- TakeReviewDialog: the dialog reviews and keeps a recorded MIDI take (MidiRecorder::keep), no proposal is staged; the
  audit's `studio:proposals show` is wrong against the code. Corrected to `none:playback` (the reason key covering
  recording, as actionRecord and actionRecordArm). Its parity entry (exempt: recording) stays.

## R5 Consent single store (parked)
- The CLI keeps mock/replay consent scopes in the song workspace view preferences (`studio.consent`,
  src/cli/studio_provider.cpp); the window keeps remote provider consent in the Qt ConsentStore
  (include/midigenesis/qt/consent.h). The scopes are disjoint today. A single store changes a security store across Qt
  and the workspace (migration, fail-closed reads). Conservative reversible lead decision: parked to split id MG-896 (first named MG-893b).
