# Feature Specification: MG-397 Global project header

**Feature Branch**: `worktree-agent-ade5b958be22aaf8b` (spec directory `397-mg-397-global-project-header`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-397 Global project header: Show song, branch, revision, save status and active provider badges/text. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Status reflects actual committed state and no ambiguous saved indicator. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (`--shell=studio2`, MG-392..MG-396) has a header with workspace tabs, the level
toggle and the global transport bar. The information architecture (MG-309, docs/round3/ux/information-architecture.md
section 2) also puts in that header: the song and version, the durable revision, the save state, draft or accepted,
and the provider and task status. Today the classic window shows only a status-bar save badge (MG-342) whose text can
read just "Saved" without saying what was saved, and nothing names the branch or the providers in use. The save
model already exists: the MG-337 save tracker reaches "saved" only from a successful commit, a failure is sticky,
and the MG-343 checkpoint scheduler records draft checkpoints (which never create versions).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which revision number does the header show while an edit is not saved yet? → A: The last committed revision (the head the document observed), labelled as the last saved one ("Not saved - revision 12 is safe"); an in-memory state never gets a number.
- Q: What does the header say when the tracker's commit carried no version token (a checkpoint-only success)? → A: "Saved" with the document's committed head revision number; if no committed head exists (legacy mode) it says "Saved to file" only for a clean document with a path, otherwise "Not saved"; a bare "Saved" never appears.
- Q: Does the header replace the classic status-bar save badge? → A: No. The classic window is unchanged; the Studio 2.0 header adds its own derived label from the same document save model, so both always agree.
- Q: How is the provider kind decided without contacting anything? → A: From the registered provider profile only: Anthropic/Claude profiles are "Claude", loopback local endpoints are "Local model", others "Other provider"; an unregistered profile id is "Unknown provider". Provider jobs running now are the window's provider-backed compose jobs that are queued or running (actual job states); the Models panel's selected provider is listed with the routing table's profiles.
- Q: Is the header's state persisted? → A: No. It is derived on every relevant change and never written to the song, the workspace or settings.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know exactly what is saved (Priority: P1)

The musician glances at the header and sees whether the latest change is on disk, being written, not written yet, or
failed, and which revision is the last saved one. "Saved" is never shown before the write finished, and never without
naming the revision it refers to.

**Why this priority**: The feature's acceptance: status reflects actual committed state, no ambiguous saved indicator.

**Independent Test**: Drive the save model through every state (clean, not saved, saving, saved with revision,
failed, failed while retrying, checkpoint-only commit, read-only, file-only legacy mode) and check that the header text
and state match a table; "Saved" appears only together with a revision number taken from a successful commit.

**Acceptance Scenarios**:

1. **Given** an edit is waiting for the autosave delay, **When** the header is read, **Then** it says "Not saved" and
   names the last saved revision as safe.
2. **Given** the write of the edit succeeded, **When** the header is read, **Then** it says "Saved" with that revision.
3. **Given** the write failed, **When** later edits or checkpoints succeed, **Then** "Save failed" stays until a
   version commit succeeds, and a retry action is offered.
4. **Given** the song is open read-only (held by another window), **When** the header is read, **Then** it says
   "Read-only" and never "Saved" or "Not saved" for changes it cannot make.

---

### User Story 2 - Which song, branch and revision am I on (Priority: P1)

The header names the song title, the branch (main or a named draft/alternative) and the current revision number, and
says whether the music shown is accepted (main) or a draft branch.

**Independent Test**: Attach a workspace, commit edits; the revision label follows the committed head; on a draft
branch the header says Draft as text (not colour alone).

---

### User Story 3 - Which providers are active (Priority: P2)

The header shows "Offline" when every role uses the built-in algorithms, or names each configured provider kind in use
(Claude, local model) as text badges, with the number of provider jobs queued or running now. Opening the header details
never sends anything.

**Independent Test**: With an all-offline routing the badge says Offline; with roles routed to a profile the badge
names it; with provider jobs running the count matches; no network object is created by building the header.

---

### User Story 4 - Draft checkpoint status (Priority: P3)

The header details say when unsaved drafts (plan source, session notes) were last kept by the periodic checkpoint, or
that the last checkpoint failed, without calling drafts a saved version.

**Independent Test**: After a checkpoint the detail names its time; after a failed checkpoint the header save state is
"Save failed" (critical persistence unavailable) until a later success.

### Edge Cases

- New empty legacy document (no workspace, no file): "No changes", no revision claimed.
- Legacy mode with a file: the revision is never a durable workspace revision; the header says "Saved to file" only
  when the document is clean and has a path, otherwise "Not saved"; it never shows a workspace revision number.
- Committed without a version (checkpoint-only success reported to the tracker): the header names the current head
  revision from the document, never an empty "Saved".
- Failure with no message: "Save failed" with a generic reason, still sticky.
- Very long song or branch names are elided in the label but complete in the tooltip and spoken name.
- Provider profile referenced by routing but not registered: shown as "unknown provider" text, not hidden.
- Reopen or startup recovery: the header shows the stored head revision and the tracker's state after attach; it
  never triggers a provider request, resume or save by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Studio 2.0 header MUST show, as text, the song title, branch name, draft/accepted status, current
  revision label, save state and provider status; each element has a spoken name and a tooltip with details.
- **FR-002**: The save state MUST use only the glossary labels Saved, Saving, Not saved, Save failed (MG-310/MG-313)
  plus No changes, Read-only and Saved to file (legacy) for states the glossary does not cover.
- **FR-003**: "Saved" MUST be shown only when the save model's last transition was a successful commit, and MUST name
  the committed revision (from the commit token, or the document's committed head when the commit carried no token).
- **FR-004**: "Save failed" MUST stay until a later version commit succeeds; it MUST offer the existing Retry save
  command and say that the last saved revision is safe when one exists.
- **FR-005**: The header MUST be derived from the save model, checkpoint view, document revision and routing table each
  time they change (document change, save state change, routing change, job change); it keeps no copy of song state.
- **FR-006**: The provider status MUST be "Offline" when the default and every role route offline, otherwise list the
  distinct provider kinds routed to (Claude, Local model, other or unknown) and the number of provider jobs queued or running now;
  it MUST NOT create a provider, network object or consent prompt.
- **FR-007**: Checkpoint status MUST be shown as draft information (last kept time, or the failure), never as a saved
  revision.
- **FR-008**: The classic window and its status-bar save badge MUST be unchanged.
- **FR-009**: While changes are not saved or saving failed, the header MUST name the last committed revision as safe
  (when one exists) and never number an uncommitted state.
- **FR-010**: The header view MUST be derivable without the GUI toolkit (testable in the toolkit-free core build).
- **FR-011**: Header text, tooltips and spoken names MUST NOT contain an endpoint origin, key, token, e-mail address or
  file path (provider kind and profile label only; the song title as the person named it).

### Non-Goals

- Task count breakdown per state (MG-400 progress and notifications); branch switching or renaming from the header
  (versions features); tempo/key/meter (in the MG-396 transport bar); editing the song title.

### Key Entities

- **Header input**: song title, branch name and whether it is main, attached/legacy/read-only mode, document revision
  token, save view, checkpoint view, route targets and provider profile kinds, running provider job count.
- **Header view** (derived, never saved): text and state for each element, detail tooltips, spoken names, retry offered.

### Data ownership

The song workspace owns revisions and branches; the save tracker owns the save state; the routing table owns provider
choices. The header derives text from them and stores nothing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a table of at least 12 save-model situations, 100% of header texts match the expected label, and no
  situation that is not a successful commit produces "Saved".
- **SC-002**: Over 200 random sequences of save-model events, "Saved" is shown if and only if the last event was a
  commit, and it always names a revision.
- **SC-003**: On a real attached workspace, after each of 5 committed edits the header revision equals the committed
  head sequence.
- **SC-004**: Building and refreshing the header creates zero network objects and zero consent prompts.
- **SC-005**: All existing classic save-badge and shell tests pass unchanged.

## Assumptions

- The branch is "main" for the studio document today (it attaches to the main branch); draft branches show when a
  later feature attaches to them; the model supports any branch name now.
- Provider kind is derived from the registered provider profile (Claude/Anthropic, local loopback endpoint, other).
- The time of the last checkpoint is the stored checkpoint record's UTC time, shown as UTC text (hh:mm:ss UTC).
