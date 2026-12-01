# Research: MG-462 Offline fallback choice

## R1 - What a fallback after an AI failure should look like

- **Decision**: Offer one explicit path forward (continue offline with native algorithms) next to the failed work, say
  specifically what failed and what the choice does and does not do (no request sent, earlier candidates kept), and let
  the person take it or leave it.
- **Rationale**: S830 (PAIR guidebook, "Provide paths forward from failure", "Return control to the user"): when the AI
  fails, hand control back with situational awareness and next steps, and explain the specific limitation. S310
  (Amershi et al. G9/G17 efficient correction and global control) and S396 (error messages that say what happened and
  what to do) agree. autocreator.md section 6 forbids silent remote fallback.
- **Alternatives**: automatic offline fallback (rejected: silent; the person loses the choice and may not notice that a
  model is no longer used); offering another remote provider here (rejected: needs fresh consent; that is MG-494/MG-461).

## R2 - One authority per record

- **Decision**: The choice reuses `ResumeRouter::switchProvider` (assignment history, unknown-outcome refusal) and
  `ProviderPauseLog::resolve(ContinueOffline)`; no new table or event kind.
- **Rationale**: Avoids a second path that could diverge on refusals (unknown requests, stale version, read-only).
- **Alternatives**: a dedicated `fallback.chosen` event (rejected: duplicates the assignment event, which already names
  the actor and reason).

## R3 - Matching pauses to tasks

- **Decision**: A pause belongs to the unfinished tasks whose current role and provider profile equal the pause's
  ledger attempt's role and profile; unmatched pauses are offers of their own.
- **Rationale**: Ledger attempts carry role and profile, not task ids (MG-485 data model); every pause stays reachable.
- **Alternatives**: require a task link on pauses (rejected: schema change for no user benefit here).

## Sources

S830 (new, this feature), S310, S396 (existing).
