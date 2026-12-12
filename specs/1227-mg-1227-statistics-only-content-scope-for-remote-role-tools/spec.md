# Feature Specification: Statistics-only content scope for remote role tools

**Feature Branch**: `1227-mg-1227-statistics-only-content-scope-for-remote-role-tools` (spec directory; work happens on the
group branch `feat/mg-1227-1254-provider-audit`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1227 (owner 2026-12-11 22:07 EST via PM, "Allocate as backlog now (Recommended)"; started in group
G-D on 2026-12-12): "A musician starting a tool-using remote role task can choose a content scope \"statistics only\";
then song.notes is not offered (or returns no note events) and the privacy summary says so." Source group PG-03 (AI
privacy). Nearest features: MG-611 (role tool sets), MG-660, MG-591 (privacy summary), MG-488 (context minimization).

## Context

A role task that uses tools can read the song through its read tools. One of them, `song.notes`, returns the literal
note events (pitch, onset, duration, velocity) of a bar range. Every other read tool returns summaries or statistics
(counts, ranges, harmony, sections, metrics). A person who is willing to share statistics about the song with a remote
model but not the notes themselves has no way to say so today: the only choices are to run the role with all its tools
or without tools. This feature adds a per-task content scope with two values: "literal notes" (today's behaviour, the
default) and "statistics only".

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: Which tools count as "note events"? → A: Exactly `song.notes`, the only song read tool that returns note events.
  Every other offered tool returns statistics, summaries or staged proposals; the list is one named constant so later
  tools can be added to it.
- Q: How is a `song.notes` call refused under statistics only? → A: The tool is not offered, so a call to it is a call
  to a tool that was not offered; the strict tool loop already refuses such a call (code `tool.unknown`): no handler of
  that turn runs, no note event is returned and the loop stops. No new refusal path is invented.
- Q: Where can the person choose the scope? → A: On the role tool policy of a composer session (session binding), on
  the workspace binding used by the studio, and on the studio command `studio role run` with
  `--content-scope literal-notes|statistics-only` (default `literal-notes`). The result reports `content_scope`.
- Q: What does the privacy summary say? → A: With statistics only, one extra statement (id `content_scope`) says that
  role tools share statistics only and that note events are not offered. With the default scope the summary is byte
  for byte what it is today.
- Q: Does the scope change the musical summary sent with every request? → A: No. The musical summary
  (minimalScoreContext) already holds statistics only (counts and ranges, no note events); the scope governs the tools.
- Q: Does any other tool return the score's notes? → A: Yes, the workspace binding's `song.read` returns the full
  canonical score when its optional parameter `include_score` is set. Under statistics only that parameter is not
  offered (and is dropped if it ever reaches the handler); `song.read` itself stays offered (implementation finding,
  2026-12-12).
- Q: Is the chosen scope visible after the run (observability)? → A: Yes, in the run's result (`content_scope` and the
  reduced `tools_offered` count); the refused call appears in the tool-loop events as an unknown tool. No new stored
  record is added (the scope is a per-task setting).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a role task without sharing note events (Priority: P1)

A musician starts a tool-using role task on a remote provider and chooses the content scope "statistics only". The
model is offered the role's tools except `song.notes`; if the model still asks for `song.notes`, the call is refused and
no note events reach it.

**Why this priority**: This is the privacy guarantee the feature exists for.

**Independent Test**: With a mock provider that records the tool list of every request, run a role task with
statistics only: no recorded request lists `song.notes`. With a scripted mock that calls `song.notes`, the loop refuses
the call and no tool result contains note events.

**Acceptance Scenarios**:

1. **Given** a role whose tool set includes `song.notes` and the scope statistics only, **When** the role task sends
   its first request to the mock provider, **Then** the recorded tool list has no `song.notes` entry and keeps every
   other tool of the role.
2. **Given** the scope statistics only and a scripted mock that calls `song.notes`, **When** the tool loop handles that
   call, **Then** the loop refuses it (`tool.unknown`), no handler runs, no tool result holds a note event, and nothing
   is resent.
3. **Given** `studio role run` with `--content-scope statistics-only` and a mock provider, **When** it runs, **Then** the
   result reports `content_scope: statistics_only` and the tools offered exclude `song.notes`.

---

### User Story 2 - See the scope before sending (Priority: P2)

Before anything is sent, the privacy summary ("what is sent and to whom") states that role tools share statistics only.

**Why this priority**: The person must be able to check what the setting does before consenting.

**Independent Test**: Build the privacy summary for a Claude provider with statistics only and compare its text to a
golden; build it with the default scope and compare it to today's text.

**Acceptance Scenarios**:

1. **Given** statistics only, **When** the summary is built, **Then** it holds a `content_scope` statement whose text
   equals the golden sentence.
2. **Given** the default scope, **When** the summary is built, **Then** it has no `content_scope` statement and its
   text equals today's text.

---

### User Story 3 - Default behaviour unchanged (Priority: P1)

A musician who does not choose a scope gets literal notes, exactly as today.

**Independent Test**: The existing role tool set goldens and tests pass unchanged; the default policy offers
`song.notes` to every role that lists it.

**Acceptance Scenarios**:

1. **Given** the default policy, **When** the role's tools are built, **Then** `song.notes` is offered to every role
   whose set lists it and the offered list equals today's list.

### Edge Cases

- A role whose set does not list `song.notes` (analysis roles without it, offline roles): the scope changes nothing.
- An unknown scope name on the command line is a usage error (exit 2, `studio.usage.content_scope`); nothing is sent.
- `--dry-run` with statistics only reports the reduced tool count and sends nothing.
- A provider that never asks for a tool: the scope only changes the offered list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a content scope with exactly two values, `literal_notes` (default) and
  `statistics_only`, for tool-using role tasks.
- **FR-002**: With `statistics_only`, the tool list of every request of the role task MUST NOT contain
  `song.notes`, `song.plan` or `song.motifs` (nor `song.read`'s `include_score` parameter), in both the session binding
  and the workspace binding; every other tool of the role's set is offered as before.
- **FR-003**: With `statistics_only`, a call to a withheld tool from the model MUST be refused by the tool loop as a call to a
  tool that was not offered: no handler runs, no note event is returned, the refusal is not resent.
- **FR-004**: The privacy summary MUST carry one statement with id `content_scope` stating the statistics-only scope
  when (and only when) the scope is `statistics_only`.
- **FR-005**: With `literal_notes` (default) the offered tools, the role tool set goldens and the privacy summary text
  MUST be identical to the behaviour before this feature.
- **FR-006**: `studio role run` MUST accept `--content-scope literal-notes|statistics-only` (default `literal-notes`),
  refuse any other value with `studio.usage.content_scope` (exit 2) before anything is sent, and report
  `content_scope` (`literal_notes` | `statistics_only`) in its result, also on `--dry-run`.
- **FR-007**: The scope MUST be enforced where the tool list is built (not only in a user interface), so every route
  that builds the role's tools through the policy or the workspace binding obeys it.
- **FR-008**: The core part stays free of Qt and network code; all tests use mock providers only (no real sends).

- **FR-009**: The run result MUST report the scope and the offered tool count, so the scope can be checked after the run.
- **FR-011**: With `statistics_only`, no request of a role task run through these tools (system text, tool definitions,
  tool results) may carry the pitch, position, length or velocity of a note of the song, including notes written as
  plan patches, nor a theme's pitches or scale degrees. The one exception is the pitch range
  (lowest and highest pitch per track) in `song.summary`, which is a statistic.
- **FR-010**: The scope MUST apply to every provider kind that runs role tools (Claude, an approved compatible server,
  a local server and mocks); "remote" in the title names the main use, not a restriction.

### Key Entities

- **Content scope**: the per-task choice `literal_notes` | `statistics_only`.
- **Note-event tool list**: the named tools withheld under statistics only (`song.notes`, `song.plan`, `song.motifs`).
- **Privacy statement `content_scope`**: one sentence in the privacy summary, present only for statistics only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of recorded mock requests of a statistics-only role task, the offered tool list has 0
  `song.notes` entries (AC-1).
- **SC-002**: A scripted `song.notes` call under statistics only yields 0 executed handlers and 0 note events in any
  tool result (AC-2).
- **SC-003**: The statistics-only privacy summary text equals its golden; the default summary text is unchanged (AC-3).
- **SC-004**: All existing role tool goldens and tests pass unchanged with the default scope (AC-4).

## Assumptions

- Tools checked (review finding, 2026-12-12). Withheld: `song.notes` (events), `song.plan` (the MGL text carries PATCH
  notes and theme pitches), `song.motifs` (scale degrees and durations), `song.read`'s `include_score`. Still offered,
  because they return no note events: `song.summary` (per track: count, lowest and highest pitch), `song.sections`,
  `song.harmony` (chords), `song.metrics` (aggregate values), `song.check_draft` (issues, track and bar of a change,
  metric values), `song.propose_change` (receipt), `song.read` without the score (revision, track names, counts),
  `song.history` (revision records), `song.propose` (candidate ids). All other registry tools in the sets compute only
  from their arguments or a catalogue and never read the song.
- Remaining limit: `song.check_draft` names the id of a locked or overlapping note in a refusal, so a model could learn
  that some note exists; it never gives that note's pitch, position, length or velocity.
- Remaining limit: the pitch range of a track with one or two notes is those notes' pitches.
- Remaining limit: the scope covers the tools. The prompts that the composer session's own role steps write are not
  filtered and may quote the plan, so no session route may present this scope as covering a whole session. No product
  route sets it for a session today; `studio role run` sends only the role's fixed text and the person's task.
- The scope is chosen per task; it is not stored in songs or workspaces.
- The Studio GUI control for the scope is out of scope here (the policy field is the seam a GUI can set later).
