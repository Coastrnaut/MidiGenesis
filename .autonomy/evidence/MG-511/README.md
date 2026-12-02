# MG-511 evidence

Logs of the comparison journey feature (red phase, builds, journey and merge runs) are alongside.

## Amendment 2026-12-01: the Compare dock in the Studio 2.0 shell (gap of the MG-552/MG-554 journeys)

The compare and professional journeys recorded a gap: the candidate comparison panels (MG-497..506) were tested on their
own but not placed in the shell. View > Compare candidates (Alt+V, C; `actionShowCompare`) opens the Compare dock
(`dockCompare`, tabbed with the AI composer) with the tabs Candidates, Differences, Side by side, A/B, Metrics, Notes,
Preferences, Revision and Ranking, plus "Candidate decisions..." (Alt+D) for the MG-507..510 window (Edit > Candidate
decisions... is unchanged). Opening a candidate in the browser fills every view and loads the MG-500 A/B pair (A = base
version, B = candidate) into the studio's single transport (`MainWindow::transport()`, owner candidate_audition), so
the song and the A/B sides never play at once; Ctrl+T switches sides (listed as `compare.abToggle`). The revision tab
offers the offline route only (no provider sender is set by the dock). Access keys that were Alt plus a menu-bar letter
were changed in the panels so none clashes (keyboard.md "Compare dock"). Test (written first): `test_journey_followups`
(compareDockInTheShell); the MG-552 compare journey and the MG-554 professional journey use the dock. Also recorded in
`docs/round3/migration.md`.
