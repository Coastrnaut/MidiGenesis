# Research: MG-595 AI activity view

Sources: S1062, S1063, S1064, S1065 (docs/round4/research/ai-activity-view.md; source register).

## R1 - One place, from durable records
- Decision: one read model combining existing read models; no new storage.
- Rationale: visibility of system status (S1064); reuse keeps one authority per number (task cards, inbox, cost view).
- Alternatives: a new event stream for "activity" (duplicate authority; could disagree with records).

## R2 - Counts, not percentages
- Decision: "N of M tasks finished" plus per-state counts, never a percent or time estimate.
- Rationale: determinate progress needs a known end (S1065); AI task durations are unknown.
- Alternatives: percent of tasks (implies duration), spinner only (no information).

## R3 - Menu-free entry
- Decision: permanent status-bar button (S1063) plus a dock.
- Alternatives: View menu only (forbidden as the only path), header button (MG-584 owns the header layout).

## R4 - Linked details
- Decision: every row carries a link; the host routes it to the existing detail panel (S1062 G11: access to why).
