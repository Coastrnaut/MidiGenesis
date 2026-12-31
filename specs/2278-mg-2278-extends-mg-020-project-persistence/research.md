# Research: MG-2278

## R1 Behaviour already present
- Decision: test-addition; MG-1632 code at mainwindow.cpp ~763 and ~1479 keeps the journal on No/Escape/close; workspace
  question Escape = Open read-only (~160), and read-only shutdown writes nothing (test_studio_recovery
  openReadOnlyWritesNothing uses the code decider, not the dialog).
- Gap closed here: the workspace screen's real dialog (Escape, close button, Open read-only button) through MainWindow
  with `workspaceDir` and `workspaceRecoveryPrompt = true` has no test; and no test asks the same journal again in a
  second window for all three classic paths at once.

## R2 Lost journal and the behaviour of MG-020 as passed
- Decision: `setRecoveryOfferDecider([]{ return JournalOffer::Discard; })` removes the journal without a question. The test
  runs it in its own slot: the oracle must report "journal gone", so the oracle can see a loss.
- MG-020's passed behaviour itself (a decline deletes) is `MG-2278-a-decline-deletes.patch`, outside the repository; it is
  run only with the owner's yes (decision 484).
- Alternative: a build flag reverting product code (rejected: product code must not carry test switches).

## R3 Oracle
- Classic: bytes of recovery.mgj before and after; second MainWindow on the same folder reports `doc_->hasRecovery()`.
- Workspace: SHA-256 of every file in the workspace folder before and after; second open asks the recovery question
  (counted through the dialog Answerer).
