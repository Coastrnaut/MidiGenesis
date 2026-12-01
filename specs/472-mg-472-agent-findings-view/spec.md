# Feature Specification: MG-472 Agent findings view

**Feature Branch**: `472-mg-472-agent-findings-view`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-472 Agent findings view: Display localized severity, explanation and linked bars/tracks. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Navigate directly to note/section; metric caveats. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-471 (conservative sequencing predecessor; MG-467..471 are being built
in parallel and are not required by this feature). Findings already reach durable storage in two places: the
bar-linked findings that came with a validated result (candidate rationale records, MG-455) and the cited finding of
every evaluated critique round (MG-374). The independent critic's full findings (with severity, measured values and
supporting notes, MG-216) are computed but not stored. This feature adds one append-only findings record per task for
a critic report (so its severity survives restart) and one read-only findings view over all three durable sources of a
song session. The song and every record belong to the workspace; the view never changes music, never reads
transcripts or raw provider responses and never contacts a provider.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which stored records count as agent findings? → A: Three durable sources only: critic findings records (new, this feature), findings inside candidate rationale records (MG-455) and the cited finding of each critique round (MG-374). Specialist findings that were never stored are not shown; nothing is recomputed.
- Q: Where does a "severity" come from when a record has none? → A: Nowhere: it is shown as "severity not recorded". Levels exist only for a recorded 0..1 severity (high >= 0.67, medium >= 0.34, low below), always written as words.
- Q: What does "navigate directly to note/section" deliver in this feature? → A: A navigation target per finding (track, bars, ticks, sections covering the bars, present and missing cited notes) resolved against the current head of the session's branch, emitted by the panel on Enter or double-click. Wiring the target into the piano roll and timeline is the shell's job later (the signal is the seam).
- Q: How is a finding with a metric caveated? → A: With the metric registry entry (direction, kind, advisory range, unknown conditions) plus the measurement basis sentence; an unregistered metric says no caveats are available. Stated findings are labelled as the result's own statement.
- Q: How is a critic report persisted and when? → A: Only when a caller records it (no automatic critic run): one findings event per (task, report content), subject = task, payload with every finding; identical content is stored once; an empty report stores nothing; read-only and unknown tasks are refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what the specialists found, where, and how serious (Priority: P1)

During or after a session the musician opens the findings view and sees one row per stored finding: which role
reported it, the severity as recorded (or "severity not recorded"), the explanation, and exactly where it applies
(track, bars, section, notes). Rows are ordered by recorded severity, then by position in the song.

**Why this priority**: Core scope - localized severity, explanation and linked bars/tracks.

**Independent Test**: For a fixture session with a stored critic report, a stored result summary with findings and a
stored critique round, the view lists exactly those findings with fields equal to the stored records (oracle), and
viewing writes nothing.

### User Story 2 - Jump straight to the music (Priority: P1)

From a finding the musician jumps directly to the place it names: the bars and track in the editor, the notes it cites
when they still exist, or the section that contains the bars.

**Why this priority**: Acceptance - navigate directly to note/section.

**Independent Test**: Each finding resolves to a navigation target (track, bar range, tick range, section label and the
cited note ids still present); the panel emits that target on activation by keyboard (Enter) and by double-click.

### User Story 3 - Understand what a measured finding does and does not mean (Priority: P2)

A finding based on a metric shows its caveats: the metric's direction (what a higher value means, never "better"), its
kind (neutral descriptor or stylistic convention), the advisory range, when it is unknown, and that it is a symbolic
measurement, not a judgement of quality or taste. Findings stated by a result are labelled as the result's own
statement, not a measurement and not the model's reasoning.

**Why this priority**: Acceptance - metric caveats.

**Independent Test**: Every metric finding carries the registry caveats of its metric and the measurement basis; every
stated finding carries the stated-finding label; no text claims listening, reasoning or quality.

### Edge Cases

- A cited note no longer exists in the current song: the target keeps the bars and says the note is no longer present.
- Bars outside the current song: the target is kept, the section is "none".
- A metric not in the registry: caveat "this metric is not in the registry; no caveats are available".
- A damaged findings record: the view reports it as a note and still lists the other findings.
- No findings: the view says so plainly.
- Read-only workspace: viewing works; recording a critic report is refused.
- Recording the same critic report twice stores it once; an empty report stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A critic report (MG-216) for a durable task MAY be recorded as one append-only findings record holding every finding's metric, kind, bars, track, measured value, typical value, deviation, severity, confidence, cited notes, locked flag, explanation and advisory suggestion; recording is idempotent, needs a writable workspace and an existing task.
- **FR-002**: The findings view of a session MUST list every finding of the session's tasks from stored critic findings records, candidate rationale records and critique round records, each with its source, role, task, severity (recorded value and level, or "not recorded"), explanation, track, first bar and bar count.
- **FR-003**: Severity levels MUST be derived only from a recorded severity (high >= 0.67, medium >= 0.34, low otherwise) and shown as words, never colour alone; findings without a recorded severity say "severity not recorded".
- **FR-004**: Each finding MUST resolve to a navigation target against the current head of the session's branch: track, bar range, tick range, section labels covering the bars, and which cited notes are still present.
- **FR-005**: The panel MUST let the person navigate to a finding's target by keyboard and pointer, and expose the target as a signal for the editors.
- **FR-006**: Metric findings MUST show the metric registry caveats (direction, kind, advisory range, unknown conditions) and the measurement basis; stated findings MUST show that they are the result's own statement.
- **FR-007**: Findings MUST be ordered by recorded severity (descending, not recorded last), then first bar, track, source and record order.
- **FR-008**: Damaged records MUST be reported as notes, never silently dropped and never stopping the view.
- **FR-009**: The panel MUST be keyboard reachable with spoken names, a table with headings, a caveat area and the full view as text.

### Non-functional Requirements

- **NFR-001**: Viewing stores nothing and contacts no provider; the core part has no Qt and no network.
- **NFR-002**: Records hold no credentials, paths, transcripts or raw provider responses.
- **NFR-003**: A session with 64 tasks and 4096 findings builds its view in under 2 seconds on the reference host (Release).

### Non-goals

- Running the critic automatically, filtering by role or status (MG-477), timeline overlays of findings (MG-470),
  editing music from a finding, audio audition.

### Key Entities

- **Findings record**: task, role, source, findings (as in FR-001), time.
- **Agent finding (view row)**: source, role, task, severity, explanation, location, caveats, navigation target.
- **Navigation target**: track, bars, ticks, sections, present and missing note ids.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of listed fields equal the stored records for the fixture session.
- **SC-002**: 100% of fixture findings resolve to the oracle navigation target; activation emits it by keyboard and pointer.
- **SC-003**: 100% of metric findings carry their registry caveats; 0 texts claim listening, reasoning or quality.
- **SC-004**: Viewing creates 0 records; recording one report twice creates 1 record.

## Assumptions

- Sections come from the current head of the session's branch; a finding stays tied to its bars even if sections move.
- Critique rounds store no severity, rationale findings store none; both show "severity not recorded".
- The panel is standalone; the Studio 2.0 shell and the editors connect to its navigation signal later.
