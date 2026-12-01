# Feature Specification: MG-452 Plan editing

**Feature Branch**: `452-mg-452-plan-editing`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-452 Plan editing: Edit structured musical brief and plan visually before starting task graph. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Validate and preview; user can reject plan or create alternative. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-451 (plan card, in flight in another worktree; see the divergence
note in plan.md). Today a song session is created directly from a brief text and a generated task plan, and the person
can only approve or reject the plan after the session exists (guided and collaborative modes). This feature adds a
plan draft that the person edits before any session or task exists: the structured brief (prompt, genre, mood, key,
tempo, metre, target duration, instruments, constraints), the song sections (names and lengths in bars) and which kinds
of work run (song-wide and per section). The plan draft belongs to the song workspace and to the person; it is saved
in the workspace as an append-only history of plan revisions, never sent anywhere, and never written into the music.
Only the person edits, rejects, branches or starts a plan; agents and the system cannot.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where are plan revisions stored, given that sessions do not exist yet? → A: In the workspace store as content-addressed brief blobs plus append-only plan events whose subject is the workspace id (no schema migration); a plan's identity is the event id of its first revision.
- Q: What does "stale" mean for a plan save? → A: The save names the head revision hash it was prepared from (none for a new plan); inside the single write transaction the current head is re-read and any difference refuses the save with nothing stored.
- Q: What happens to a rejected plan? → A: It stays listed with status rejected and its reason; saving a newer revision returns it to draft; start is refused while the newest decision after the newest revision is a rejection.
- Q: Is start atomic with session creation? → A: The session is created in one transaction (existing session service), then the start decision is recorded. If the second write fails the error names the created session; the plan stays draft and a second start would be refused only by the person's review (documented limitation, no automatic retry).
- Q: Which disabled-kind rule keeps the order valid? → A: Remaining tasks inherit the prerequisites of removed tasks transitively (if bass waited for harmony and harmony is off, bass waits for harmony's prerequisites), so every ordering of the full plan among remaining tasks is preserved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit and preview the plan before starting (Priority: P1)

The musician opens the plan editor, changes the tempo, renames the "verse" section, lengthens the chorus to 8 bars,
turns off the expression pass and adds an instrument. They press Preview and see, in plain language, the sections with
their bar ranges, the total length and estimated duration, and the list of tasks (role and region) that would be
planned, with any problems listed by field.

**Why this priority**: The person shapes the plan before any work (and any cost) starts.

**Independent Test**: Editing fields then previewing produces the exact section bar ranges, task list and duration
estimate of a hand-computed oracle; previewing stores nothing and changes no song version.

**Acceptance Scenarios**:

1. **Given** a plan with sections intro 4, verse 8, chorus 8 at 120 BPM in 4/4, **When** previewed, **Then** bars are 1-4, 5-12, 13-20, the estimate is 40 seconds and the task list matches the default song plan for those sections.
2. **Given** expression is turned off, **When** previewed, **Then** no expression task is listed and the remaining order is kept.
3. **Given** a tempo of 0 and an empty section name, **When** previewed, **Then** the preview is marked invalid and lists both problems with their fields; Start is refused.

---

### User Story 2 - Save, reject or create an alternative (Priority: P1)

The musician saves the plan; later they reject it with a reason, or create an alternative ("Plan B") from it and edit
that one instead. The original stays intact and both remain listed with their status.

**Why this priority**: Acceptance - the person can reject a plan or create an alternative.

**Independent Test**: Saving twice records two revisions; rejecting records a decision and the plan shows "rejected";
an alternative has its own history and names its source; the source plan's revisions are byte-identical afterwards;
all of it is listed identically after reopening the workspace.

**Acceptance Scenarios**:

1. **Given** a saved plan, **When** the person rejects it with a reason, **Then** its status is rejected, the reason is kept and it cannot be started until edited and saved again.
2. **Given** a saved plan, **When** the person creates an alternative, **Then** a new plan with the same content, its own name and a link to the source revision is listed; the source is unchanged.
3. **Given** two editors hold the same plan revision, **When** one saves first, **Then** the second save is refused as stale and nothing is stored.

---

### User Story 3 - Start the task graph from an accepted plan (Priority: P2)

When satisfied, the musician starts a session from the plan: one session with the brief and exactly the previewed task
graph is created on the chosen branch. The plan shows "started" and the session id.

**Why this priority**: Connects editing to the existing durable session; without it editing would be a dead end.

**Independent Test**: Starting creates a session whose tasks equal the previewed graph; starting an invalid, rejected
or stale plan is refused and creates nothing; no provider work is queued or sent.

**Acceptance Scenarios**:

1. **Given** a valid saved plan, **When** started in guided mode on main, **Then** a session exists with the previewed tasks (all queued) and the plan status is started.
2. **Given** an agent or the system attempts to start, save or reject a plan, **Then** it is refused.

### Edge Cases

- Section count 0 or above 64, total bars above the plan limit, overlapping or empty labels, duplicate labels.
- Tempo outside 20-300 BPM, metre denominators that are not 1, 2, 4, 8, 16 or 32, numerators outside 1-32.
- Target duration that differs from the estimate by more than 25% is a warning, not an error.
- Every kind of work turned off: invalid (nothing to plan).
- Text with control characters or beyond limits is refused per field.
- Read-only workspace: listing and preview work; save, reject, alternative and start are refused with nothing stored.
- A stored plan revision whose bytes no longer match its hash is reported as damaged, never silently used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan draft MUST hold the structured brief (prompt, genre, mood, key, tempo, metre, target duration, instruments, constraints), an ordered list of sections (label, length in bars) and the enabled kinds of song-wide and per-section work.
- **FR-002**: Validation MUST report every problem as a diagnostic with a stable code, the field it concerns and a plain message, and distinguish errors (block start) from warnings.
- **FR-003**: Preview MUST derive, without storing anything, the section bar ranges, total bars, estimated duration, the exact task graph that start would create and a plain-language description.
- **FR-004**: The task graph of a preview MUST equal the existing default song plan for the same sections when every kind is enabled, and MUST omit disabled kinds while keeping every remaining ordering (a task waits for everything it waited for through removed tasks).
- **FR-005**: Saving MUST append an immutable, content-addressed plan revision naming its predecessor; a save prepared against an older revision MUST be refused as stale with nothing stored.
- **FR-006**: Rejecting MUST record the person's decision with an optional reason; a rejected plan MUST NOT start until a newer revision is saved.
- **FR-007**: Creating an alternative MUST create a new plan whose first revision has the source content, a new name and a link to the source plan and revision; the source MUST remain unchanged.
- **FR-008**: Starting MUST refuse invalid, rejected, stale or already started plans, and otherwise create exactly one session with the brief text and the previewed graph, then record the start with the session id.
- **FR-009**: Only the person MAY save, reject, branch or start plans; agent and system callers MUST be refused.
- **FR-010**: Listing and loading MUST reconstruct every plan, its status, revisions and links from durable records after reopen, verifying content hashes.
- **FR-011**: Typing in the editor MUST NOT store, start or send anything; only explicit Save, Reject, Alternative and Start write.
- **FR-012**: The plan editor MUST be fully keyboard operable with spoken names for every control and show problems as text (not colour alone).

### Non-functional Requirements

- **NFR-001**: Validation and preview of a 64-section plan complete in under 50 ms on the reference host (measured in tests, not a claim of universal speed).
- **NFR-002**: No network, provider or transcript access anywhere in this feature; the core part has no Qt dependency.
- **NFR-003**: Plan records contain no credentials, personal paths or provider data.

### Non-goals

- Choosing providers per role (MG-484/MG-461), milestone policy (MG-458), editing the MGL plan text (MG-464), or editing a plan after its session started (later revisions use the session's own plan decisions).
- Generating a plan from the natural-language prompt (MG-447..451).

### Key Entities

- **Plan draft**: structured brief, sections and enabled kinds of work.
- **Plan**: identity, name, ordered revisions, optional source link, status (draft, rejected, started).
- **Plan revision**: immutable content plus predecessor, author (always the person) and time.
- **Plan decision**: reject (with reason) or start (with session id).
- **Plan preview**: diagnostics, section ranges, task graph, totals and description.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the reference plans in the tests, 100% of previewed bar ranges, task lists and duration estimates equal the hand-computed oracle.
- **SC-002**: 100% of invalid fields in the negative fixture are reported with their field; zero invalid plans can be started.
- **SC-003**: After reopen, every saved plan, revision, rejection, alternative and start is listed identically (zero differences).
- **SC-004**: Zero song versions, sessions or provider requests are created by editing, previewing, saving, rejecting or branching plans.
- **SC-005**: Every plan editor control is reachable by keyboard and has a spoken name.

## Assumptions

- The MG-447 structured brief is not merged yet; this feature defines the plan draft's own brief fields. When MG-447
  lands, the lead maps its brief into the plan draft (divergence note in plan.md).
- Estimated duration = total bars x beats per bar (numerator x 4 / denominator) x 60 / tempo; it is an estimate from
  the plan, not a measurement of music.
- Existing behaviour is unchanged: sessions created directly (without a plan draft), the MG-358 default song plan and
  the guided/collaborative plan decisions keep working; their existing tests remain the regression proof.
- The plan editor is a standalone panel; the Studio 2.0 shell hosts it later (as with earlier undocked panels).
