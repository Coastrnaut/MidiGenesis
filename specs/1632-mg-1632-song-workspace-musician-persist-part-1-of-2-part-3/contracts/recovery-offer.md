# Contract: legacy recovery offer (studio)

| Answer | Buttons / keys | Journal afterwards | Song | Status line |
|--------|----------------|--------------------|------|-------------|
| Restore | Yes (the default), Enter | becomes this window's journal | restored | "Restored the last autosaved state from the recovery journal." |
| Keep for later | No, Escape, close button | byte-identical; this window autosaves to `<stem>-N<ext>` | unchanged | "Kept the recovery journal for later; it will be offered again at the next start." |
| Discard, confirmed | Discard, then "&Discard" | deleted | unchanged | "Discarded the recovery journal." |
| Discard, not confirmed | Discard, then "&Keep" / Enter / Escape / close | byte-identical (as Keep for later) | unchanged | as Keep for later |

If the journal cannot be deleted: "The recovery journal could not be deleted; it is kept." Restore failure: the existing
message; the journal is not deleted.

Code seam: `MainWindow::setRecoveryOfferDecider(std::function<JournalOffer()>)`; `setRecoveryDecider(std::function<bool()>)`
maps true to Restore and false to a discard without a second question (callers from code, FR-009).

The offer is the standard question "Recover" (QMessageBox::question with Yes, No and Discard, default Yes) in
MainWindow::build; its text: "A recovery journal was found. Restore the last autosaved state?" followed by what No and
Discard do. The confirmation is `confirmJournalDiscard` (src/gui/recovery_prompt.cpp).

Workspace recovery question (MG-346): Escape and the close button choose Open read-only (explicit escape button).
