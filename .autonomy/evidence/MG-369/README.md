# MG-369 evidence

Logs of the autonomous mode feature (red phase, core and Release tests, mode test outputs) are alongside.

## Amendment 2026-12-01: the session's own Promote draft control (gap of the MG-557 journey)

The autonomous journey recorded a gap: the person could promote the draft only with Edit > Merge from branch, so the
promotion was not recorded as the session's decision. The spec requires explicit person promotion (FR-007) and reuses
the MG-368 rules; the Run controls tab of the AI composer (`SessionControlsBar`) now has "Promote draft..." (Alt+M,
`sessionPromote`) for autonomous and collaborative sessions. It asks for confirmation, then calls
`AutonomousMode::promote` (or `CollaborativeMode::promote`, which keeps its milestone rule) with a main-branch bridge
of the person: main gains exactly one merge version equal to the draft and the promotion decision is stored on the
session. A closed (cancelled or completed) session is refused by the mode authority with its reason shown; its draft is
still merged with Edit > Merge from branch. The studio shows the promoted song at once (F6). Test (written first):
`test_journey_followups` (autonomousPromoteControl). Logs: `followup-journeys-20261201/red-test_journey_followups.txt`,
green run alongside. Also recorded in `docs/round3/migration.md`.
