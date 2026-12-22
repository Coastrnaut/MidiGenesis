# Research: MG-2430

## R1 Where the announcement is raised
- Decision: a new AlertKind::AiChange in the MG-537 AlertCenter (status bar source, polite).
- Rationale: the alert centre already raises QAccessibleAnnouncementEvent on Qt 6.8+, mirrors the text into the status
  bar, never moves focus and never opens a window; tests already capture its events.
- Alternatives: announcing on the composer panel (not present on every page); a live-region label (no UIA live region
  support in Qt Widgets).

## R2 Which changes count as AI changes
- Decision: composer session approvals whose proposal author is ProposalAuthorKind::Provider or OfflineEngine;
  Person-authored proposals and manual edits are not announced.
- Rationale: the author is already recorded per proposal (MG-834); it is the only route with a recorded AI author.
- Alternatives: announcing every StudioDocument::approve (would announce the person's own planner and register edits).

## R3 What changed
- Decision: diff the song before and after the approval: tracks whose notes differ (by stable id, else by index), the
  bar range of the added, removed or changed notes (1-based bars by the time map); no note change reads "song settings".
- Rationale: the snapshot before and after are both available at approval; the wording stays factual.

## R4 Repeats
- Decision: the AiChange kind clears its last text before posting, so equal texts (two refusals with the same reason)
  are each announced.
- Rationale: each approval is a new decision (spec Clarifications).

## R5 Planted variant
- Decision: a test-only switch on the main window (setAiChangeAnnouncements(false)) restores the MG-308 passed wiring;
  the check function reports "no AI change announcement" for the planted run.
