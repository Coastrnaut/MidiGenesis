# Research: MG-2278

## R1 Behaviour already present
- Decision: test-addition; MG-1632 code at mainwindow.cpp ~763 and ~1479 keeps the journal on No/Escape/close; workspace
  question Escape = Open read-only (~160), and read-only shutdown writes nothing (test_studio_recovery
  openReadOnlyWritesNothing uses the code decider, not the dialog).
- Gap closed here: the workspace screen's real dialog (Escape, close button, Open read-only button) through MainWindow
  with `workspaceDir` and `workspaceRecoveryPrompt = true` has no test; and no test asks the same journal again in a
  second window for all three classic paths at once with the planted case.

## R2 Planted case
- Decision: `setRecoveryOfferDecider([]{ return JournalOffer::Discard; })` reproduces MG-020's passed decline. The test
  runs it in its own slot and asserts the oracle reports "journal gone", so a reverted product would fail ac01.
- Alternative: a build flag reverting product code (rejected: product code must not carry test switches).

## R3 Oracle
- Classic: bytes of recovery.mgj before and after; second MainWindow on the same folder reports `doc_->hasRecovery()`.
- Workspace: SHA-256 of every file in the workspace folder before and after; second open asks the recovery question
  (counted through the dialog Answerer).
