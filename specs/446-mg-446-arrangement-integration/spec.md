# Feature Specification: MG-446 Arrangement integration

**Feature Branch**: `446-mg-446-arrangement-integration`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-446 Arrangement integration: Plan, rearrange and export full song after restart. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact duration, conductor track, constraints and branch provenance. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-445 and closes the "Arrangement and musical timeline" phase
(MG-432..MG-446). It adds no new user-facing capability: it is the phase integration gate, an automated end-to-end
check that the phase's features work together on one durable song workspace through a restart, using the large
fixture (160 bars, 20 tracks, 100,000 notes). All state belongs to the song workspace; exports are derived files.

## Clarifications

### Session 2026-11-30

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which export is checked for "exact duration" and "conductor track"? → A: The existing Standard MIDI File export (format 1): its first track is the conductor (title, metre, tempo, key, section markers, end of track at the song's end tick); the file is read back and re-imported to compare note counts. The studio-level check also writes the production export folder to a new directory and reads its song file back.
- Q: How is "after restart" made honest in a test? → A: Core: drop every service and bridge object, then open a new service over the same store; studio: destroy the studio document, then attach a new one to the same on-disk workspace directory (a real SQLite file reopened).
- Q: What counts as branch provenance? → A: For each branch: kind (main/alternative/draft), the author and reason of its head version, and its fork point (forked-from version for the alternative; first parent for the agent candidate); for main: every version authored by the person, the plan version present in history.
- Q: Which template is used? → A: The first non-historical catalog template (deterministic), so the test does not depend on a hand-picked form.
- Q: Is the gate's timing a requirement? → A: No; seed, rearrange, reopen, export and total times are printed as measurements only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan, rearrange, restart, export (Priority: P1)

The musician plans a 160-bar song (form and length constraints, energy targets, timeline overview), rearranges it
(moves a section, locks the intro with a reason, makes a template alternative on its own branch while an agent stores a
candidate on a draft branch), closes the studio, reopens the same workspace days later and exports the full song and
the alternative.

**Why this priority**: The phase's acceptance - exact duration, conductor track, constraints and branch provenance -
must hold end to end, not only per feature.

**Independent Test**: The scenario runs automatically on an in-memory workspace (core, every preset) and on an on-disk
workspace that is closed and reopened (studio document), with checks at each step.

**Acceptance Scenarios**:

1. **Given** the plan was committed, **When** the workspace is reopened, **Then** the main head, the alternative and the agent candidate have exactly their pre-restart tokens and the history is unchanged.
2. **Given** the reopened song, **When** it is exported, **Then** the file's conductor track carries tempo, metre, key and section markers and no notes; its end equals the song's end tick (160 bars) and the duration in seconds equals the song's tempo map (320.000 s at 120 BPM in 4/4); every note is present on re-import.
3. **Given** the alternative branch, **When** it is exported, **Then** its duration equals the template's total bars exactly.
4. **Given** the reopened workspace, **Then** the form and length constraints are identical on main and on the alternative.
5. **Given** the reopened workspace, **Then** provenance is explicit: the alternative is an alternative branch forked from a main version, made by the person with the template reason; the agent candidate is a draft branch by agent:<role>; every main version is by the person.

---

### User Story 2 - Locks and read models still hold after restart (Priority: P1)

After reopening, the intro region lock still refuses agent changes inside it, the agent overlay lists the stored
candidate and the timeline comparison of main and the alternative reads without changing any branch.

**Why this priority**: Durable locks and honest read models across restart are Round 3 invariants.

**Independent Test**: Same scenario; branch heads before and after reading are equal; the locked agent change is refused.

**Acceptance Scenarios**:

1. **Given** the intro is locked after restart, **When** an agent candidate changes a note in it, **Then** it is refused and nothing is stored.
2. **Given** the overlay and the comparison are read, **Then** no branch head moves.

### Edge Cases

- A template alternative blocked by the intro lock is refused first (fail closed); after the person unlocks, it is stored.
- Exports never write over an existing folder (production export refuses an existing destination).
- Timings of the large fixture are printed as measurements only, never as pass thresholds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST run plan (constraints, energy target, timeline model), rearrange (section move, region lock, template alternative, agent candidate), restart, export and read-model steps on the large fixture in one workspace.
- **FR-002**: Restart MUST be a fresh open of the same store (core) and of the same on-disk workspace (studio), with no state carried in memory.
- **FR-003**: Exact duration: export end tick = song end tick; duration in seconds = the song's tempo map at that tick; alternative end = template bars x bar length.
- **FR-004**: Conductor track: the first exported track carries tempo, metre, key and marker meta events and no note events; every composition track follows.
- **FR-005**: Constraints: identical (ids, kinds, values, hard flags) after restart on main and the alternative.
- **FR-006**: Branch provenance: branch kinds, authors, reasons and fork points as stated in US1 AC5.
- **FR-007**: Region lock refusal and read-only overlay/comparison after restart as in US2.
- **FR-008**: The gate MUST NOT use any network service and MUST record timings as measurements only.

### Key Entities

- **Gate run**: steps, tokens before/after restart, export summaries, timings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the gate's checks pass in the core-only preset and in the Release preset.
- **SC-002**: Exported duration differs from the expected duration by 0 ticks and 0 microseconds.
- **SC-003**: 0 branch heads change while reading the overlay and comparison after restart.

## Assumptions

- The gate is an automated check, not a user study and not a listening test.
- The phase's panels stay undocked; docking them belongs to the studio shell features (MG-392..406).
