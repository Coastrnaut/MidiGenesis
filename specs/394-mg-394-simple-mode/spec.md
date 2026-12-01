# Feature Specification: MG-394 Simple mode

**Feature Branch**: `worktree-agent-ae993ddbb57e86810` (spec directory `394-mg-394-simple-mode`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-394 Simple mode: AI-first onboarding with prompt, musical settings, progress and next action. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: First song journey within 3 primary actions after project setup. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (MG-393, `--shell=studio2`) opens on the Compose workspace. Today a first song needs
a menu, a modal wizard and a separate playback command (MG-303/MG-314 baseline journey J1). AutoCreator section 4
makes AI-first the default: create song, prompt and musical settings, progress, listen, review. This feature fills the
Compose workspace in the Simple level with that flow, inline (not modal), and names exactly one next action at every
step. "AI-first" here means the musician describes the song in words; the song is made by the existing offline
composition engine. Planning with a configured model stays available through More options (the existing composition
dialog) and its consent rules; this page never contacts a provider.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Does "AI-first" require a model provider? → A: No. It means the musician describes the song in words and the studio interprets it (offline prompt compiler and planner); offline is the default (constitution II). Model planning stays in More options (existing dialog with consent); a later Compose feature may add provider planning to this page through the shared provider pipeline.
- Q: Which actions count as primary in the journey? → A: The MG-314 rules: button presses and menu commands that advance the task are primary; typing text and waiting are not; project setup (opening or creating the song workspace) is a precondition outside the count. The Studio 2.0 journey is Create song (1) then Listen (2); Open in Edit would be the third.
- Q: How does the harness reach the new journey without changing the committed MG-314 baseline? → A: The tool gets a `--shell studio2` mode that runs only the Studio 2.0 first-song journey (S1/simple) on a fresh song workspace and prints one summary line; a new CTest checks that line. The classic baseline journeys, their committed counts and `ux.usability_baseline` are unchanged.
- Q: Is the song saved after Create song? → A: In an attached song workspace every completed job is one committed version (MG-327), so no Save step exists; the page states it. In legacy mode the page says the song is not saved to a file yet and points to File > Save (honest status, no new save path).
- Q: Which settings are offered and what are the limits? → A: Style (genre preset), tempo 40-200 BPM, length 60-1,200 s, key (12 tonics, major or minor), each optional; the same limits as the composition dialog; seed changes on every Create song / Try again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First song in at most three primary actions (Priority: P1)

After project setup (a song workspace is open), a musician types a description of the song, presses Create song,
sees the actual job state while it is made, then presses Listen and hears it. The next action (Open in Edit) leads
into editing.

**Why this priority**: The acceptance of this feature (AutoCreator section 7 design target).

**Independent Test**: The MG-314 usability harness drives the real window offscreen: it types a description, clicks
Create song, waits for the job, clicks the next action (Listen), and counts primary actions; the song is a committed
version in the workspace and playback has started.

**Acceptance Scenarios**:

1. **Given** an open song workspace with an empty song, **When** the musician types a description and presses Create
   song, **Then** one composition job starts and the page shows its actual state.
2. **Given** the job finished, **When** the page updates, **Then** the next action is Listen, and the song is saved as
   a version of the song workspace.
3. **Given** the song is playing, **When** the page updates, **Then** the next action is Open in Edit.

---

### User Story 2 - Musical settings (Priority: P1)

The musician may choose a style, tempo, length and key; each defaults to "from the description". A chosen setting
overrides what the description says; values outside the allowed range are refused with a reason before anything
starts.

**Why this priority**: "musical settings" is in the scope; explicit control over AI interpretation (S310 guideline).

**Independent Test**: The brief compiler produces the chosen tempo and key regardless of the description; each
invalid setting is refused with a distinct reason and nothing starts.

---

### User Story 3 - Honest progress and recovery from failure (Priority: P2)

While the song is being made the page shows the job state in words (queued, running, done, failed, cancelled), never
a percentage or time estimate it does not have. Cancel stops it. A failed or cancelled job leaves the song unchanged
and offers Try again.

**Why this priority**: AutoCreator section 4: actual task counts and statuses, not invented progress.

**Independent Test**: The flow state table: every state names exactly one next action; no status text contains a
percentage or a time estimate; a failed or cancelled job changes nothing in the song.

---

### User Story 4 - Empty state tells what to do (Priority: P2)

An empty song shows a one-line explanation and the description field with Create song disabled until something is
described or chosen.

**Independent Test**: With an empty brief, Create song is disabled and the state text explains the first step.

### Edge Cases

- Create song while a job runs: refused (one job at a time from this page).
- A description longer than 4,000 characters: refused with a reason.
- The song is read-only (another instance holds the workspace): the page says nothing will be saved; a completed job
  is refused by the workspace exactly as other edits are (MG-327).
- Legacy (no workspace) mode: the page says the song is not saved to a file yet and points to File > Save.
- Try again uses a new seed, so a new song differs from the failed or previous attempt.
- Editing the description after a song was created keeps Listen / Open in Edit as the next action; Create song stays
  available to make a new version.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the Studio 2.0 shell, the Compose workspace MUST show the Simple page: state text, a description
  field, style, tempo, length and key settings (each "From the description" by default), Create song, Cancel (while
  creating), one named next-action button, the actual job state and the save state.
- **FR-002**: Create song MUST compile the description and settings with the existing offline prompt compiler and
  planner into one composition request, with explicit settings overriding the description, and start exactly one
  composition job through the window's job path; nothing is sent to any provider.
- **FR-003**: The brief MUST be refused before any job starts when it is empty (no description and no setting), longer
  than 4,000 characters, or has an unknown style, a tempo outside 40-200 BPM, a length outside 60-1,200 seconds or an
  unknown key; the reason is shown.
- **FR-004**: The flow MUST name exactly one next action per state: Describe your song (empty), Create song (ready),
  Cancel (creating), Listen (created), Open in Edit (playing), Try again (failed or cancelled).
- **FR-005**: Status texts MUST report the actual job state and MUST NOT show percentages or time estimates.
- **FR-006**: A completed job MUST replace the song as one change through the document (one committed version in an
  attached song workspace); failed or cancelled jobs MUST NOT change the song.
- **FR-007**: Listen MUST start playback through the shared transport (same command as Play); Open in Edit MUST
  switch to the Edit workspace through the workspace command.
- **FR-008**: More options MUST open the existing composition dialog (Generate > Compose), keeping model planning and
  its consent behaviour unchanged.
- **FR-009**: The usability harness (MG-314) MUST measure the Studio 2.0 first-song journey after project setup and
  fail when it needs more than three primary actions or does not end with a committed, playing song.

### Non-Goals

- Model planning from this page, plan preview and review (later Compose features), detailed per-instrument settings,
  the professional Compose layout (MG-395), any change to the classic shell.

### Key Entities

- **Brief**: description text plus optional style, tempo, length, key and a seed.
- **First-song flow**: state (empty, ready, creating, created, listened, failed, cancelled), the job it waits for, the
  next action.

### Data ownership

The song belongs to the song workspace / document; the page holds only the unsent brief and the flow state (view
state, not saved in the song). The created song's request is stored with the song as today (composition metadata).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated harness, the first song is heard after at most 3 primary actions (target) counted from
  an open song workspace, in 3 of 3 runs with identical counts.
- **SC-002**: 100% of invalid briefs (7 refusal kinds) start no job and change nothing.
- **SC-003**: 100% of flow states name exactly one next action and no status text contains a percentage or time
  estimate.
- **SC-004**: After the journey, reopening the workspace shows the same song (note count equal) with no save step.

## Assumptions

- "Project setup" = a song workspace folder is created or opened before the journey (excluded from the count, as in
  the MG-314 precondition rule).
- Typing the description is text entry, not a primary action (MG-314 counting rules); clicks of Create song and Listen
  are primary actions.
- The offline engine's duration default applies when neither the description nor the settings give a length.
