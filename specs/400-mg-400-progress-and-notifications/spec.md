# Feature Specification: MG-400 Progress and notifications

**Feature Branch**: `worktree-agent-ade5b958be22aaf8b` (spec directory `400-mg-400-progress-and-notifications`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-400 Progress and notifications: Provide nonmodal status, actionable errors and background job summaries. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No modal spam for routine work; error details accessible. Preserve existing functionality and approved Round 3 decisions."

**Context**: Today routine results (compose finished, export done, job failed) appear as transient status-bar messages
that vanish after the next message, background jobs are listed only in the Jobs dock, and the MG-313 trust language
(docs/round3/ux/messages.json) defines banners that say what happened, what is safe, what is not saved and what to do -
but nothing in the studio shows them yet. Modal dialogs are reserved for blocking decisions (recovery, unsaved close,
consent, destructive removal). The Studio 2.0 shell (`--shell=studio2`) has a project header (MG-397) below which a
notification area fits.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Where does the notification area live in studio2? → A: A banner row directly below the project header (hidden when nothing unresolved is above info level) plus a "Notifications" dock (`dockNotifications`, bottom, tabbed with Jobs) holding the history list, the selected notice's details and the job summary; View > Panels > Notifications opens it.
- Q: Do routine (info/success) notices expire? → A: They are never shown as a banner and never block; they stay in the history (bounded at 200) - no timers, no animation (reduced motion respected by construction).
- Q: How are save failures detected? → A: From the document's save state (MG-337 tracker via saveStateChanged): entering Failed posts one sticky error with key "save"; the next state that is not Failed resolves it. The banner's Retry save triggers the existing actionRetrySave.
- Q: How are job outcomes captured? → A: From JobManager::jobFinished (actual state string), one notice per job id (key "job:<id>"); the summary is recomputed from JobManager states, which gains a read-only state count accessor.
- Q: Is "no modal spam" measured or assumed? → A: Measured: the GUI test installs an application event filter counting modal windows shown during a routine sequence and requires 0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Routine work never interrupts (Priority: P1)

The musician composes, saves, exports and runs background jobs; results appear as nonmodal notices in the notification
area and history, never as a dialog that must be dismissed.

**Why this priority**: Acceptance: no modal spam for routine work.

**Independent Test**: Run a sequence of routine operations (compose job to completion, a failing job, an export, an
autosave, a status message) in studio2; zero modal windows open; each produced one notice.

**Acceptance Scenarios**:

1. **Given** a background job finishes, **When** the result is known, **Then** one notice names the job and its
   actual outcome (done, failed, cancelled, timeout) without a dialog.
2. **Given** the same routine message repeats, **When** it is posted again, **Then** the existing notice is updated with
   a count instead of a new entry.

---

### User Story 2 - Errors say what is safe and what to do (Priority: P1)

When saving fails or a job fails, a banner shows the title, what happened, what is safe, what is not saved and the
available actions (for a save failure: Retry save). The banner stays until the problem is resolved or dismissed; the
full details are readable by keyboard and screen reader.

**Independent Test**: Inject a storage failure: a sticky error banner appears with the MG-313 fields and a Retry save
action bound to the existing command; after a successful retry the banner resolves itself. A failed job produces an
error notice whose details (job name, state, message) are reachable by keyboard and have spoken names.

---

### User Story 3 - Background job summary (Priority: P2)

The notification area shows the actual counts of background jobs by state (queued, running, failed) - no percentage or
time estimate - and opens the Jobs panel.

**Independent Test**: Start, finish and fail jobs; the summary counts equal the job manager's states at each step.

### Edge Cases

- Many notices: history keeps the latest 200; older ones are dropped oldest-first (view data only, never song data).
- An error resolves (save succeeds): its banner closes and the history keeps the entry marked resolved.
- Messages with paths or keys: notices show the message as given by the existing code paths, which already redact keys;
  the notification center adds no paths of its own.
- Classic window: unchanged (status bar and Jobs dock as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A notification model MUST hold notices with severity (info, success, warning, error), source (job, save,
  status, provider, export), title, happened, safe, notSaved, actions and details; routine notices (info, success) are
  never modal and never sticky.
- **FR-002**: Notices with the same key MUST coalesce (count increments, text updated) rather than duplicate.
- **FR-003**: Errors MUST be sticky until resolved by their source or dismissed by the person; a save failure resolves
  when the next version commit succeeds.
- **FR-004**: In studio2 the notification area MUST show the most severe unresolved notice as a banner with its actions
  and a history list with details; all of it reachable by keyboard with spoken names.
- **FR-005**: Background job outcomes MUST produce exactly one notice per finished job with the actual state; the job
  summary MUST show actual counts by state, no percentage or estimate.
- **FR-006**: Status-bar messages in studio2 MUST also be recorded as info notices (coalesced), so nothing is lost when
  the status bar changes.
- **FR-007**: Routine operations MUST NOT open modal dialogs; modal dialogs remain only for blocking decisions
  (recovery choice, unsaved close, consent, destructive confirmation).
- **FR-008**: The notification model MUST be usable without the GUI toolkit; it stores nothing in the song or the
  workspace and contacts nothing.
- **FR-009**: A new error MUST be announced to assistive technology without moving keyboard focus; the notification
  area only reports save failures - pausing paid work while saving fails stays with the existing save tracker.

### Non-Goals

- Windows toast notifications, sounds, persistence of notices across restarts, provider task DAG progress (MG-4xx
  agent visualization).

### Key Entities

- **Notice**: id, key, severity, source, title, happened, safe, notSaved, actions, details, count, sticky, resolved,
  time.
- **Job summary**: counts by state (queued, running, done, failed, cancelled, timeout).

### Data ownership

The notification center owns only its in-memory notice list (view data). Save state belongs to the save tracker, job
state to the job manager.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A routine sequence of at least 6 operations opens 0 modal windows in studio2.
- **SC-002**: 100% of finished jobs produce exactly one notice with the actual state; summary counts equal the job
  manager's at every step.
- **SC-003**: A save failure produces a sticky banner with the 4 MG-313 fields and Retry save; it resolves after the
  successful retry.
- **SC-004**: Every notice's details are reachable by keyboard and have spoken names.

## Assumptions

- Notice text for save failures follows the MG-313 save-failed messages; other sources pass their existing messages.
