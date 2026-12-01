# Feature Specification: MG-448 Quick-start flow

**Feature Branch**: `448-mg-448-quick-start-flow`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-448 Quick-start flow: New song wizard with offline default, provider choices and project location. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Creates persistent workspace before generation; cancel preserves draft. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-447 (song brief, save before dispatch). The new song belongs to a new
song workspace folder the musician chooses; the wizard's choices (title, brief, provider choice, location) are the
musician's draft. Before the workspace exists the draft is kept per user on this computer (no song data in any
shared place); after creation it lives in the workspace. Provider choices store only an opaque provider profile
reference (never a key, token, account or path). Existing behaviour that stays unchanged: the classic composition
wizard, the Simple compose page (MG-394), opening an existing workspace, provider settings and consent (MG-482..496).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: When exactly is the song workspace created? → A: Only when Create song is pressed on the last step (not when a location is typed), so cancelling earlier creates nothing on disk; creation = folder, project lock, database, initial version, then one checkpoint holding the brief (`composer.brief`) and the provider choice (`composer.provider`).
- Q: Where is the pre-creation draft kept and when is it written? → A: In the per-user application settings group `quickstart/` as one versioned text record (`mg.composer.quickstart/1`), written on every Next, on Cancel and when the dialog closes; cleared after a successful creation. It holds no credentials; a malformed or newer record is ignored with a notice.
- Q: What does the wizard do after creation when "Start planning now" is checked? → A: It obtains a brief ticket from the new workspace (MG-447 saveForDispatch) and emits the planning request with it; cancelling or a refusal at that point keeps the workspace and its brief. The option defaults to on; with it off, the song is created and opened only.
- Q: Which folder name is proposed? → A: The title with `<>:"/\|?*` and control characters replaced by `-`, trimmed of spaces and trailing periods, at most 80 characters, "Untitled song" when empty, a reserved device name suffixed with " song"; if the folder exists and is not empty, " 2", " 3", ... is appended in the proposal (an occupied target is still refused at creation).
- Q: Which locations are warned about? → A: UNC paths (`\\server\share`) as network shares, and paths with a component named OneDrive (or starting with "OneDrive -"), Dropbox, Google Drive, iCloudDrive or Box as synchronised folders (case-insensitive). Warnings never block.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start a new song in a few steps, offline by default (Priority: P1)

The musician chooses "New song", gives a title and a description (the MG-447 brief), keeps the default "Offline
(native algorithms)" or picks a configured provider, confirms where the song folder will be created, and presses
Create song. The song workspace is created and saved on disk first; only afterwards can planning or generation start.

**Why this priority**: First-song journey (target: first song in at most 3 primary actions after setup) and the
acceptance gate "creates persistent workspace before generation".

**Independent Test**: Run the wizard with defaults; at the moment generation is requested, the workspace folder and
its database exist, the brief and provider choice are stored in it, and no provider was contacted.

**Acceptance Scenarios**:

1. **Given** the wizard opens, **When** the musician looks at the provider step, **Then** "Offline (native algorithms)"
   is selected and no provider has been contacted.
2. **Given** a title, description and location, **When** Create song is pressed, **Then** the song workspace is created
   and the brief and provider choice are stored in it before any generation request is made.
3. **Given** "Start planning now" is checked, **When** the song is created, **Then** the planning request carries a
   brief ticket from the new workspace (MG-447) and is issued only after creation succeeded.

---

### User Story 2 - Cancel without losing what was typed (Priority: P1)

The musician can cancel at any step. Cancelling never deletes anything: before creation, the typed title,
description, provider choice and location are kept and offered again the next time the wizard opens; after creation
(for example while planning runs or is refused), the song workspace and its stored brief remain.

**Why this priority**: Acceptance gate "cancel preserves draft".

**Independent Test**: Type values, cancel, reopen the wizard (same values shown, nothing created on disk); create a
song, cancel during the planning step, reopen the workspace (brief present).

**Acceptance Scenarios**:

1. **Given** values typed and no workspace created, **When** Cancel is pressed, **Then** no folder or file is created and
   reopening the wizard shows the same values.
2. **Given** a created workspace, **When** the musician cancels planning, **Then** the workspace and the stored brief
   remain and nothing is deleted.
3. **Given** a song was created successfully, **When** the wizard opens again, **Then** the kept draft is cleared (the
   draft now lives in the song).

---

### User Story 3 - Choose a provider and a safe location (Priority: P2)

The provider step lists the offline option and every configured provider profile by name, kind and model. Choosing a
remote provider never sends anything: consent and budget are asked when a request is actually made. The location
step proposes a folder name from the title, refuses names Windows cannot use, and warns about network shares and
cloud-synchronised folders (live database files there risk corruption; use archive export to move songs).

**Why this priority**: Correct provider and location choices prevent later privacy and durability problems.

**Independent Test**: Profile list equals the configured registry plus offline; folder-name and location tables.

**Acceptance Scenarios**:

1. **Given** a configured Claude-like and local Qwen-like profile, **When** the provider step shows, **Then** both are
   listed with the offline option first and selected by default.
2. **Given** a location inside a network share or a synchronised folder, **When** checked, **Then** a warning explains
   the risk and the musician may continue or choose another place.
3. **Given** an existing non-empty folder with the proposed name, **When** Create song is pressed, **Then** the wizard
   refuses (never overwrites or mixes into another folder) and suggests a new name.

### Edge Cases

- Title empty: the folder name defaults to "Untitled song"; reserved device names (CON, NUL, COM1...) and trailing
  spaces or periods are adjusted; characters `<>:"/\|?*` and control characters are replaced.
- Path too long for the database file (over 240 characters) is refused with the reason.
- A relative path or a path without a drive or share is refused.
- An existing workspace at the target (folder already holds a song) is refused: open it instead.
- Workspace creation fails (permissions, disk full): nothing is reported as created, the draft is kept, and the error
  says what is safe.
- A previously chosen provider profile that is no longer configured is shown as missing (never silently replaced by
  another provider); offline remains available.
- The kept pre-creation draft is malformed or of an unknown version: the wizard starts empty and says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wizard MUST collect a title, the MG-447 brief, a provider choice and a location, in that order, with
  Back, Next, Cancel and Create song.
- **FR-002**: The provider choice MUST default to the offline (native algorithms) option and MUST list configured
  provider profiles; selecting one MUST NOT contact any provider.
- **FR-003**: The provider choice MUST be stored as an opaque profile reference only; a reference to a missing
  profile MUST be reported, never substituted.
- **FR-004**: The location step MUST propose a valid folder name from the title and MUST refuse invalid, relative,
  too-long and occupied targets; it MUST warn (not refuse) for network shares and synchronised folders.
- **FR-005**: Create song MUST create and open the song workspace and store the brief and the provider choice in it
  before any planning or generation is requested; if creation or storing fails, nothing is requested.
- **FR-006**: Cancel MUST NOT delete or overwrite anything; before creation the typed values MUST be kept per user and
  offered again; after creation the workspace and its stored brief MUST remain.
- **FR-007**: After a successful creation the pre-creation draft MUST be cleared.
- **FR-008**: The kept draft MUST contain no credentials and MUST be validated when read back.
- **FR-009**: Every control MUST have an accessible name and be reachable by keyboard.

### Key Entities

- **Quick-start draft**: title, brief, provider profile reference, parent location; versioned; kept per user before
  creation.
- **Location check**: proposed folder, blocking problems, warnings.
- **Provider option**: profile id, label, kind, model, remote flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested creations the workspace and stored brief exist before the first generation request.
- **SC-002**: Cancelling at each of the 4 steps creates 0 files before creation and deletes 0 files after creation;
  reopening shows the same values.
- **SC-003**: A first song is created with at most 3 primary actions after the description is typed (Next, Next,
  Create song with defaults).
- **SC-004**: 0 outbound requests during the whole wizard.

## Assumptions

- The workspace is a folder `<parent>/<folder name>` holding `workspace.sqlite` (MG-323/325); the `.mgworkspace`
  extension remains subject to the compatibility ADR, so no extension is forced.
- The per-user pre-creation draft lives in the user's application settings (the same place provider profiles are
  kept), never in the repository or a shared folder.
- "Generation" after creation is the MG-447 planning request; full generation pipelines arrive in later features.
- The wizard is a dialog; adding a "New song" entry to the Studio 2.0 shell is a seam for MG-402..406.

## Non-goals

- No provider configuration, key entry or consent dialog inside the wizard.
- No archive import or template choice (MG-449 adds templates).
- No change to the classic composition wizard.
