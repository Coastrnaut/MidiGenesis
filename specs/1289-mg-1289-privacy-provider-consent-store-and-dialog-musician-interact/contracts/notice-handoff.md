# Contract: handoff from the failure notice (MG-1289)

Core (mg_core): `std::optional<HandoffScope> handoffScopeForOffer(const OfflineFallbackOffer&)`.

Panel (`OfflineFallbackPanel`):
- `setHandoffOpener(HandoffOpener)`, `hasHandoffOpener()`, `handoffButton()` (object name `offlineFallbackHandoff`,
  text "Han&d off..." (Alt+D; Alt+H is the Help menu), accessible name "Hand off the session's unfinished work").
- `openHandoff()`: false with status "Select the work to hand off first; nothing was changed." (no row), "This item has
  no song session to hand off; nothing was changed." (no session), "The handoff is not available here; nothing was
  changed." (no opener); else calls the opener and returns its result.
- The action is disabled unless a row with a session is selected and an opener is set; without an opener its
  description says "The handoff is not available here."

Dialog helper: `ProviderHandoffDialog* openOfflineHandoff(WorkspaceService&, SessionService&, SessionId, QWidget*)`
opens the dialog (deleted on close) for the session, every role, Offline selected, preview refreshed.

Studio shell: sets the opener on the composer's offline fallback panel; with no workspace the opener returns false.
