# Research: Escape keeps the recovery journal

## R1 Which button gets Escape

- Decision: the standard question with Yes (default), No and Discard; No (NoRole) is Qt's escape button, so Escape and
  the close button keep the journal; the text says what No and Discard do. (First built with custom labels Restore /
  Keep for later / Discard...; changed during implementation because the UX inventory and its dependent checks key the
  dialog by its standard question call.)
- Rationale: Qt maps Escape and the title-bar close to the escape button; naming it explicitly avoids relying on role
  heuristics. The old Yes/No question mapped both to No, which then deleted the journal.
- Alternatives: custom labels (clearer words, but rename the dialog for the inventory, baseline, catalogue and guide
  checks); Yes/No only (no way to discard).

## R2 Confirmation of Discard

- Decision: a second QMessageBox (Warning) "Discard the autosaved changes? This cannot be undone." with Discard
  (DestructiveRole) and Keep (RejectRole, default and escape button).
- Rationale: Enter and Escape both keep; only an explicit click or mnemonic discards.

## R3 Autosave after Keep for later

- Decision: `StudioDocument::keepJournalForLater()` sets this window's journal path to the first free `<stem>-N<ext>`
  (N = 2..99) beside the kept file and marks the journal as not written by this window. If no name is free the window
  keeps the old path but stops autosaving (journal path cleared) and says so in the status line.
- Rationale: the journal is append-only and the offer restores the newest entry; writing into it would hide the kept
  state. A sibling file keeps the clean-close clearing rule of MG-345 (a window clears only what it wrote).
- Alternatives: renaming the kept journal (changes what the next start finds); pausing autosave (loses protection).

## R4 Decider seam

- Decision: a new `setRecoveryOfferDecider(std::function<JournalOffer()>)`; the old `setRecoveryDecider(bool())` wraps it
  (true = Restore, false = Discard without a second question), so tests and tools keep their meaning (FR-009).

## R5 Workspace recovery question

- Decision: keep the lambda in the MainWindow constructor and set its escape button explicitly to Open read-only (it was
  already the only RejectRole button).
