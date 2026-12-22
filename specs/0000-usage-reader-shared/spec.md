# Feature Specification: Usage reader with a 300 s limit and one shared recent reading (working name usage-reader-shared)

**Feature Branch**: `feat/usage-reader-shared` (from integ/music-drop-3907 at 512f3d6169)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Lead brief 2026-12-22 from the f200 rehearsal usage logs: Claude Code's usage report scans all local session
history and often needs more than 90 s; reads on one machine take turns, so several runs starting together block each
other; one real report had Claude Code's own heading lines but no figures and was treated as a possible model reply,
which is never retried. Extends MG-3908, MG-3773 and MG-3911.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: How long does a run wait for another run's read? → A: 330 s (the 300 s limit plus 30 s).
- Q: What if the wait runs out (the other read is still going)? → A: The run checks the shared reading once more and,
  if there is none it may use, reads the report itself, as before.
- Q: How is a "figures missing" report retried? → A: With the existing retry waits of the factory reader (3 s, 30 s,
  60 s); each try is one usage-log line.
- Q: Does a run that used a shared reading write it again? → A: No; only a real, successful read writes it.
- Q: Is a reading with no five-hour figure shared? → A: Yes, as five-hour not reported (never as 0%).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A slow usage report is still read (Priority: P1)

A factory run asks Claude Code for its usage report before sending. The report takes two minutes. The run waits for it
(up to 5 minutes) and gets the figures instead of giving up after 90 s.

**Acceptance Scenarios**:

1. **Given** a report that answers after more than 90 s and less than 300 s, **When** a run reads usage, **Then** the
   figures are read.
2. **Given** a report that does not answer within 300 s, **When** a run reads usage, **Then** the read is stopped and
   fails as a reader failure; nothing is sent.

### User Story 2 - Runs that start together read once (Priority: P1)

Four runs on the same login start at the same moment. One of them reads the report; the other three wait their turn and
then use that fresh reading instead of reading again.

**Acceptance Scenarios**:

1. **Given** four runs starting together on one login, **When** each needs a reading, **Then** exactly one report is
   read, and the other three use it, each logging it as shared with the time it was read.
2. **Given** a shared reading older than 120 s, damaged, dated in the future, or written for another login, **When** a
   run needs a reading, **Then** it is ignored and the run reads the report itself.

### User Story 3 - A report without figures is retried, not treated as a model reply (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a report with Claude Code's own heading lines but no session or weekly figures, **When** it is read,
   **Then** it is a reader failure ("figures missing") and is retried as other reader failures are.
2. **Given** other text with no usage line and no heading line, **When** it is read, **Then** it stays a suspected model
   reply and is never retried.

### User Story 4 - An unknown reading never lets a send through (Priority: P1)

**Acceptance Scenarios**:

1. **Given** every read fails (time-out, figures missing, suspected model reply), **When** a run would send, **Then**
   nothing is sent and the usage is never shown or logged as 0%.

### Edge Cases

- A shared reading whose read time is exactly 120 s old is still used; 121 s is not.
- A shared file written while another run reads it is never seen half-written.
- A shared reading never changes how old a reading counts as: the 600 s age rule uses its source read time.

## Requirements *(mandatory)*

- **FR-001**: The usage report read MUST be stopped after 300 s (one named limit); the wait for another run's read MUST
  be 330 s (the limit plus 30 s), so a waiting run outlasts a full read.
- **FR-002**: After waiting its turn, or on start, a run MUST use a shared reading when it was written at most 120 s
  before now, not in the future, for the same login, and holds valid figures; it keeps the shared reading's read time.
- **FR-003**: Only a successful read of the report writes the shared reading, replacing it whole in one step; it holds
  the figures, the read time and a one-way fingerprint of the login's settings folder, and no key, token or account name.
- **FR-004**: Each use of a shared reading MUST be one usage-log line marked shared, with the source read time.
- **FR-005**: A report holding Claude Code's own heading lines ("You are currently using your subscription to power your
  Claude Code usage" or "What's contributing to your usage?") and no figures MUST be a reader failure with reason
  "figures missing"; other unlabelled text keeps the suspected-model-reply result.
- **FR-006**: A failed or missing reading MUST never count as 0% and MUST never let a send start.
- **FR-007**: The 600 s reading age rule, the 100% weekly stop and the five-hour pause MUST stay unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: Four runs starting together make exactly 1 report read.
- **SC-002**: 0 sends happen on an unknown reading in every planted failure.
- **SC-003**: Each of the four rejected shared-file cases (stale, damaged, future-dated, other login) causes a fresh read.

## Assumptions

- The login is told apart by its settings folder (the one given to Claude Code, or the default one); two runs with the
  same folder are the same login.
- The shared reading lives beside the existing turn-taking lock in the machine's temporary folder.
- Tests use the planted stand-in for Claude Code only; the real program is never run.
