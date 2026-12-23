# Research: MG-2544

## R1 Which branches are versions
- Decision: draft branches, not archived, with one or more revisions after the fork, whose head was written by `agent:<role>` (as `ws::saveCandidate` writes, workbench_bridge.h:54-56).
- Rationale: the person's own drafts (written by the person) are not stored versions; agent drafts of every kind are (spec Clarifications Q1).
- Alternatives: read the proposal events of `studio proposals` (CLI-only event log, not a workspace API); rejected.

## R2 Inside the section
- Decision: every diff entry's start tick (before and after for a changed note) lies in `[barToTick(startBar), barToTick(startBar + bars))` of the base song's section with that label.
- Rationale: `composeAlternatives` writes inside `[startBar, endBar)` only; note ends may reach the next bar after a tie, which is still the section's passage.
- Alternatives: note ends inside too (would drop held last notes); rejected.

## R3 Showing and promoting
- Decision: show through `present`; Promote off for these rows.
- Rationale: Promote emits an orchestration record hash (side_by_side_panel.h:6, compare_dock.cpp:71); a draft-line version has none. Approval stays where it is today.

## R4 Older base
- Decision: `olderBase` when the head of the base revision's branch is no longer `forkedFrom`.
