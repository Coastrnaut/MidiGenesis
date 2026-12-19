# Feature Specification: Album loop panel with live curve, decision log and fault counts (MG-1596)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1596 (CAP-0218, AC-3): "The studio runs the autonomous album loop and shows its live anytime
curve, decision log and fault counts, matching the CLI status for the same run." Test
`backlog.cap_0218.ac03_album_loop_panel_live` (fail: the screen shows a static mock curve). Carried MG-1597 AC-4 is
reported, not implemented here.

## Clarifications

### Session 2026-12-18

- Q: Which run does the panel show? → A: The album run it started (its run number); the panel does not browse older runs in this feature.
- Q: Are track loops' own records part of the decision log? → A: No; the view lists the album session's records (budget, track, check, locate, repair, stop), the same records `auto log --album-run N` reads.
- Q: Which stop rules and passes does the panel use? → A: The brief's album and plans with the loop defaults (3 passes, patience 1, song-loop maximum 2 iterations per track, seed 1), offline provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the album loop from the studio and watch it (Priority: P1)

The musician opens the Album loop panel, picks an album brief file and presses Run. The loop runs offline in the
background on draft branches (main never changes). While it runs, the panel refreshes from the run's stored decision
records: the anytime curve (one point per album check round: round, checks met of all checks, satisfied), the decision
log (one line per record: kind, pass, reason, fault code) and the fault counts per album code. When the run ends the
panel shows the outcome.

**Acceptance Scenarios**:

1. **Given** a song workspace and a valid album brief, **When** Run is pressed, **Then** the loop runs off the screen's
   thread, the panel refreshes at least once while records are being added, and at the end it shows the outcome.
2. **Given** a finished album run N, **When** the CLI command `studio auto album-status --album-run N` is run on the same
   workspace, **Then** its curve, decision lines and fault counts equal the panel's.
3. **Given** a run, **When** it ends, **Then** main is unchanged.

### Edge Cases

- An invalid brief is refused before anything is written, with the reason in the panel status.
- An unknown album run number in the CLI is refused (`orch.auto.run_unknown`).
- A run with no album check yet shows an empty curve, never a placeholder curve.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One shared view MUST be computed from an album run's decision records: curve points (round, met, total,
  satisfied) from each album check, decision lines (seq, kind, pass, reason, code) from every record, fault counts per
  album code from each located fault, and the outcome from the stop record (empty while running).
- **FR-002**: The CLI MUST offer `studio auto album-status --project P --album-run N --json` returning that view.
- **FR-003**: The panel MUST run the album loop off the screen's thread (offline provider, the brief's plans) and refresh
  the view from the stored records while it runs (every 250 ms) and once at the end.
- **FR-004**: The panel's view MUST come only from stored records; no curve or count is drawn that the records do not hold.
- **FR-005**: Controls have accessible names (brief path, Run, curve list, decision log, fault counts, status).

### Key Entities

- **Album loop view**: run number, curve points, decision lines, fault counts, outcome.

## Success Criteria *(mandatory)*

- **SC-001**: In the test, the panel's final view equals the CLI's view of the same run (1 of 1).
- **SC-002**: The curve has one point per album check record (count equal) and the panel refreshed at least twice.
- **SC-003**: main's head is the same before and after the run.

## Assumptions

- Offline provider only (no requests, 0 USD). The fixture brief is an existing test album brief.
- Cancel and promote (MG-1597 AC-4) are not part of this feature: the album loop never promotes and is draft-only.
