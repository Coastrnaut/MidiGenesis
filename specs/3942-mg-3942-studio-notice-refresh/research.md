# Research: MG-3942

## R1 When to check
- Decision: on show, every 2 s while visible (a QTimer started in showEvent and stopped in hideEvent), and on request.
- Rationale: the sharing choices can change in other windows and the page gets no signal for them; a visible-only timer
  costs only text work.
- Alternatives: a change signal from every place that edits the policy (many owners, easy to miss one); check only on
  show (a change made while the page is open would stay unmarked).

## R2 Mark or rebuild
- Decision: mark, and rebuild only on Refresh notice.
- Rationale: ledger AC-1/AC-2; text that changes under the person's eyes without notice is worse than an honest mark.

## R3 Line names
- Decision: a small fixed map for the common ids and underscores read as spaces for the rest (spec FR-003).
- Rationale: plain words for the person; ids stay stable in the core.

## R4 Alerts
- Decision: one polite post when the set of changed lines becomes non-empty or changes; none while it stays the same.
- Rationale: the MG-537 alert center should not be flooded by the timer.
