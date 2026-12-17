# Feature Specification: MG-3635 · MGChart Qt monitoring and revision review (F26)

**Feature Branch**: `speckit/f-surfaces` (built on main before this spec; gate 20261217T051341Z, source 4e3baefae)

**Created**: 2026-12-17

**Status**: Draft (specifies the feature as built and gated, plus the known gap of the ledger note)

**Input**: Owner decision 115, 2026-12-16, programme row F26: "Integrate a Qt workspace with queue filters, title
details, revision tree, protected diffs, score explanations, evidence links and safe status controls using shared
services." Acceptance (ledger): offscreen GUI tests cover monitoring, review and cancel. F26 text: offscreen tests
exercise keyboard navigation, stale data, reconnect, cancellation and rollback; long reads never block the UI; keep the
core build Qt-free. Predecessor: MG-3634 (F25). Contracts read: MG-3629 lifecycle controller workspaces
(`plan.json`, `run.json`, `result.json`, `cancel`), the review runner's `experiment-<id>` workspaces, and the revision and
pointer records (pre-MG-3632 folder form, see Assumptions). Ledger note: the monitor panel lists only review-runner workspaces
(`experiment-<id>`), not lifecycle controller workspaces (`run.json`).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (CLAUDE.md autonomy rule; the feature is built and gated).

- Q: How is a lifecycle controller workspace (no `experiment.json`) named in the queue, so it can be selected, opened and cancelled? → A: by a derived run id: the first 32 hex characters of the SHA-256 of the workspace folder's name under the experiment folder; stable while the folder keeps its name, unique within the folder.
- Q: Where do a lifecycle controller row's state, stop and decision come from? → A: state and stop from its run record (`run.json`, explicit state), decision and promotion from its decision record (`result.json`) when present; title and question from its plan (`plan.json`); the last update time from the run record.
- Q: Does Cancel in the panel work on a lifecycle controller run? → A: yes, through the same shared cancel as `midigenesis experiment cancel`: a queued or running controller run gets the controller's own cancel request; any other state is refused with `monitor.cancel.not_running`.
- Q: Must the panel's rollback go through the MG-3632 revision store now? → A: no, not in this feature as gated: the panel keeps its own generation-checked `pointers/` folder (pre-MG-3632 divergence note); moving rollback onto the store is recorded as an open follow-up task, not claimed as done.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Watch the experiment queue (Priority: P1)

A reviewer opens the studio on an experiment folder (`midigenesis_studio --monitor DIR`) and sees every run: title,
question, state, stop reason, decision and step counts. They filter by text and by state, and move through the queue
with the keyboard.

**Why this priority**: the reviewer needs to see what runs, what stopped and why without reading JSON files.

**Independent Test**: `test_experiment_monitor` (offscreen) over a temporary folder with a running, a retained and a
failed run.

**Acceptance Scenarios**:

1. **Given** three runs, **When** the panel loads, **Then** the queue shows three rows, sorted by title then run id.
2. **Given** the queue, **When** the reviewer types in the filter (Ctrl+F) or picks a state, **Then** only matching rows
   stay visible; Escape clears the filter and all rows return.
3. **Given** the queue has focus, **When** the reviewer presses Down then Return, **Then** the next run is selected and
   its details open; F5 refreshes.
4. **Given** a lifecycle controller workspace (`plan.json`, `run.json`) in the folder, **When** the panel loads,
   **Then** it is listed with the state and stop of its run record, beside review-runner runs.

---

### User Story 2 - Review a run's revisions, scores and evidence (Priority: P1)

**Independent Test**: the same test opens the running run's details.

**Acceptance Scenarios**:

1. **Given** a run with stored revisions and a private selection pointer, **When** its details open, **Then** the
   revision tree shows the stored revisions under their parents with the current selection marked, and the run's
   choices as candidate children.
2. **Given** two revisions, **When** the reviewer asks for their diff, **Then** changed lines are shown with removed and
   added marks, and lines of a lane the plan locks are marked protected.
3. **Given** the run's choices, **When** the score tab opens, **Then** each choice shows its CHART and MIDI deltas
   (from parent and from original) and its named terms; a missing value reads "unknown", never zero.
4. **Given** the run's records, proof manifests and revision charts, **When** the evidence tab opens, **Then** each link
   shows whether the file exists and whether its recorded SHA-256 matches.

---

### User Story 3 - Stay responsive and honest when the folder is slow, changes or disappears (Priority: P1)

**Independent Test**: the same test with a delayed read model (1.5 s and 1.2 s delays), a removed run and a renamed
folder.

**Acceptance Scenarios**:

1. **Given** a read that takes 1.5 s, **When** the reviewer refreshes, **Then** the call returns at once, the status
   reads "Loading", and the event loop keeps running.
2. **Given** a slow read followed by a fast one, **When** the slow answer arrives last, **Then** it is dropped and the
   fast (newer) answer stays.
3. **Given** a running run whose record was not updated within the stale window, **Then** its state reads
   "running (no update)".
4. **Given** the folder becomes unreachable, **When** the panel refreshes, **Then** it keeps the last rows marked
   "(stale)", reads "Disconnected" and disables the controls; when the folder returns it reconnects on the next refresh.

---

### User Story 4 - Cancel a run and roll back a selection safely (Priority: P2)

**Independent Test**: the same test with confirmations replaced by fixed answers, and direct calls to the shared service.

**Acceptance Scenarios**:

1. **Given** a finished run, **Then** Cancel is disabled; **Given** a running run, **When** the reviewer declines the
   confirmation, **Then** nothing is written; **When** they confirm, **Then** a cancel request is recorded.
2. **Given** a cancel request for a finished run sent directly to the shared service, **Then** it is refused with
   `monitor.cancel.not_running`; a run id that is not 32 lowercase hex characters is refused.
3. **Given** the selection changed after the panel read it, **When** the reviewer rolls back, **Then** the rollback is
   refused as stale ("changed since it was read"); after a fresh read it applies: the prior verified revision is
   selected, the generation increases by one, and the journal records the prior and proposed pointer.
4. **Given** no earlier selection, **Then** rollback is disabled and refused with `monitor.rollback.no_prior`; a title
   with a path separator is refused (`monitor.rollback.title`).
5. **Given** an earlier selection without a verified revision record, **When** rollback is asked, **Then** it is refused
   with `monitor.rollback.unverified` and nothing changes.

### Edge Cases

- A run with no result yet reads queued; an explicit `state` in the run record wins over the derived one.
- A diff too large for the line table falls back to one replacement block.
- Records over the size cap or outside the experiment folder are not read; record paths with `..` or a root are ignored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio opens a monitor workspace on an experiment folder from the command line, without opening a song,
  refreshing every 5 s.
- **FR-002**: The queue lists every run under the folder (review-runner workspaces with `experiment.json`, and lifecycle
  controller workspaces with `run.json`), with text and state filters (queued, running, paused, completed, retained,
  failed).
- **FR-003**: Title details show the run's question, state, stop, decision and step counts.
- **FR-004**: The revision tree shows stored revisions of the run's title, the current private selection and the run's
  choices as candidates.
- **FR-005**: The diff of two revisions marks protected-lane lines.
- **FR-006**: Score explanations show deltas and named terms per choice; missing values read "unknown".
- **FR-007**: Evidence links show existence and SHA-256 agreement.
- **FR-008**: Every read runs off the UI thread; an answer older than the latest request is dropped; an unreachable
  folder keeps the last rows marked stale and reconnects on the next refresh.
- **FR-009**: Only two writes exist, each after confirmation: Cancel (queued or running runs only) and Roll back
  (generation-checked, to a verified prior revision, journaled, atomic).
- **FR-010**: Keyboard: Ctrl+F filter, Escape clears it, Up/Down move in the queue, Return opens details, F5 refreshes.
- **FR-011**: The read model behind the panel is shared with the CLI (`midigenesis experiment status|cancel`) and is
  Qt-free.
- **FR-012**: The panel opens no network connection and reads and writes only inside the experiment folder the person
  named at start-up; record paths that are absolute, rooted or contain `..` are ignored.

### Key Entities

- **Run row**: run id, title, question, state, stop, decision, promoted, stale, step counts, last update time.
- **Revision node**: id, parent, title, label, state, chart path, digests, verified, current, candidate.
- **Pointer state**: title, revision, generation, prior revisions.
- **Evidence link**: label, relative path, recorded SHA-256, exists, matches.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The offscreen test covers queue filters and keyboard, details/revisions/diff/scores/evidence, long reads,
  stale answers, reconnect, cancel and rollback, and passes in the product gate.
- **SC-002**: A refresh returns control to the reviewer in under 200 ms while a 1.5 s read runs.
- **SC-003**: Zero writes happen without confirmation; zero cancels of finished runs; zero rollbacks on a changed
  generation.
- **SC-004**: 100% of run workspaces under the folder, of both kinds, appear in the queue.
- **SC-005**: The core build stays Qt-free (the configure-time link closure guard and `governance.qt_free_core` pass).

## Assumptions

- The experiment folder is server-owned and named by the person at start-up; the panel never asks for other paths.
- Stale window: 600 s by default.
- The panel's rollback reads and writes the folder's `pointers/<title>.json` and `pointers/<title>.journal`
  (the divergence note written before MG-3632 landed). Moving rollback onto the MG-3632 revision store (title lease,
  its journal) is the intended shared service; until then the two pointer formats are separate.
- Out of scope: starting runs from the panel, provider calls, DAW work.
