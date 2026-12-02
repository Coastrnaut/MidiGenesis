# Feature Specification: MG-553 New user workflow

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `553-mg-553-new-user-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-553 New user workflow: Test offline first launch through song generation and project save. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No credentials required; durable workspace created before composing. Preserve existing functionality and approved Round 3 decisions."

**Context**: A new user installs MidiGenesis, has no AI provider, no key and no song yet. Round 3 promises that the song
lives in a durable song workspace from the start and that nothing needs credentials offline. MG-552 built a harness
that scripts journeys through the real studio. This feature scripts the new-user journey from a first launch (no
settings, empty credential store) through creating a song offline to saving it, and checks both acceptance
conditions as oracles. Results are scripted automation of the UI, not a usability result.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: Does a journey whose acceptance condition is unreachable fail, or complete with a gap? → A: It completes with a gap step and the acceptance record says `gap` for that condition; the condition is never reported as met. A condition that is reachable and false is `not_met` and fails the run.
- Q: How is "no credentials required" observed? → A: The credential store of the run counts reads and writes; any write, any credential, key or consent dialog (unexpected dialog) or any network object fails the run; reads for status display are reported but allowed.
- Q: How is "workspace before composing" observed? → A: Immediately before the first compose click the journey records whether the document is attached to a writable song workspace whose database file exists on disk and whose committed version token is non-empty; afterwards the created song must be the next committed version.
- Q: What does "save" mean in each path? → A: In a song workspace, File > Save (Ctrl+S) stores pending edits and reports the committed version; in the legacy path, Ctrl+S opens the save dialog, the journey types a file name and the saved project file must load with the same song.
- Q: Is the save-dialog cancellation probe required? → A: Yes in the legacy path: a cancelled save leaves no file and keeps the song (expected refusal), then the real save follows.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First launch to a saved song, offline (Priority: P1)

A new user starts the studio for the first time with no provider configured, describes a song, creates it, listens
and saves it. No credential, key or consent prompt appears; no network object exists.

**Why this priority**: The first-run path decides whether the product works offline for anyone.

**Independent Test**: The harness journey runs from a first launch with empty settings and credential store and ends
with an oracle that the song is saved and can be opened again, with zero credential prompts or writes.

**Acceptance Scenarios**:

1. **Given** a first launch, **When** the user creates a song from a description, **Then** it is composed offline and
   no credential or consent prompt appears.
2. **Given** the created song, **When** the user saves, **Then** the song can be opened again with the same content.

---

### User Story 2 - The song workspace exists before composing (Priority: P1)

Before the first compose action, a durable song workspace is open (stored on disk with its initial committed
version), so the first created song is already a committed version.

**Independent Test**: At the moment of the first compose action the oracle records whether a durable workspace is
open and committed; after composing the first song is a committed version in it.

**Acceptance Scenarios**:

1. **Given** the studio opened on a song workspace folder, **When** the user composes, **Then** the workspace already
   held its initial committed version beforehand and the song becomes the next committed version.
2. **Given** a first launch without a workspace folder, **When** the journey reaches the point of creating a song
   workspace, **Then** a missing in-app command is recorded as a gap with its owning feature (never faked).

### Edge Cases

- A credential or consent dialog opens: the step fails (unexpected dialog).
- A network object appears: the run fails.
- The save dialog is cancelled: covered as an expected refusal probe in the legacy path (nothing saved, song kept).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The journeys MUST start from a first launch: fresh settings, no provider profiles, an empty credential
  store that counts reads and writes, no audio device.
- **FR-002**: Journey `new_user` MUST follow the default launch path (no workspace folder given) through describe,
  create, listen and save, and record the creation of a song workspace before composing as a gap if no in-app command
  offers it.
- **FR-003**: Journey `new_user_workspace` MUST launch the studio on a new song workspace folder as a counted step,
  and record before the first compose action whether the workspace is open, writable and holds a committed version.
- **FR-004**: Oracles MUST check: song has notes; save outcome (committed version, or saved file that loads with the
  same content); zero credential writes and zero credential or consent dialogs; no network object.
- **FR-005**: The report MUST list the acceptance conditions per journey as met, not met or gap, without counting a
  gap as met.
- **FR-006**: The harness label, checker and statistics of MG-552 MUST apply unchanged.

### Key Entities

- **Acceptance record**: journey, condition (`no_credentials`, `workspace_before_compose`), status, evidence text.

## Success Criteria *(mandatory)*

- **SC-001**: Both new-user journeys complete (with at most recorded gaps) in every recorded run.
- **SC-002**: Zero credential writes and zero credential or consent prompts in every run.
- **SC-003**: In the workspace launch path, a durable committed workspace exists before the first compose action in
  every run.
- **SC-004**: Interaction counts are identical across runs; the checker accepts the record.

## Assumptions

- The default first launch (no workspace folder) is the product's real startup path today; the studio's command-line
  workspace option is the documented migration flag for opening a song workspace.
- The MG-448 quick-start wizard ("New song") exists as a panel but is not reachable in the Studio 2.0 shell on this
  build; if it becomes reachable before implementation, the journey uses it instead of the gap.
- Credential reads (status checks) are allowed; only prompts and writes would mean a credential was required.
- Non-goals: provider setup journeys, real provider calls, participant studies.
