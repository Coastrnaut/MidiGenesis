# Data model: MG-470 Timeline task events

Derived read models only.

- **TaskEventKind**: `Task | Proposal`.
- **TaskTimelineEvent**: `kind`, `card` (index into cards), `key`, `role`, `taskId`, `state`, `wholeSong`, `fromBar`/`toBar` (1-based inclusive; whole song = 1..songBars), `tracks` (scope names; empty = all), `lane`, and for proposals `candidateRevision`, `candidateBranch`, `recordHash`; `label()`.
- **TaskTimeline**: `session`, `laneRoles` (one per role, order of first task), `events` (task events in queue order, then proposals oldest first), `cards` (MG-468), `songBars`; `details(i)`, `text()`.
- **EventRect**: `event`, `x`, `y`, `w`, `h`; lane height 24 px; marker width 24 px.
