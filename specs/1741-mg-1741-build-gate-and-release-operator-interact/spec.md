# Feature Specification: Song edits go on when the worker process is unavailable (MG-1741)

**Feature Branch**: `feat/g-sound-routing` (group branch; spec folder `specs/1741-mg-1741-build-gate-and-release-operator-interact`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-1741 (source CAP-0272). AC-1: with the worker process unavailable, score edits still succeed and the
operations that need the worker are named as unavailable. Test `backlog.cap_0272.ac01_edit_without_worker` [fail: edits
fail, or the buttons fail with no reason].

## Background

The studio runs extension generators in a separate, isolated worker process (MG-096, MG-120). That process can be missing,
refused (no isolation on this computer), or it can stop while the studio is open. Today the studio then says only that the
extension "is not enabled", which is wrong once it was enabled, and nothing says which commands are affected.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Which worker process is meant? → A: The isolated worker process that runs an extension generator; it is the only
  separate worker process the studio starts for its own commands. The "campaign operations" of the source are read as the
  commands that run through it: Tools > Generate into selected track (extension). Other ids cover other processes.
- Q: Does the studio restart a stopped worker by itself? → A: No. The person enables the extension again in
  Tools > Extensions; nothing restarts or reruns behind the person's back.
- Q: Where is "unavailable" said? → A: On the command itself (its status tip and accessible description), in the
  Extensions window's row, and in the refusal when the command is used anyway.
- Q: When does the studio notice that a worker stopped? → A: Each time the Tools menu opens, the Extensions window
  refreshes, or the command is used; there is no timer and no background check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep editing when the worker is gone (Priority: P1)

A musician had an extension enabled, and its worker process stopped (or could not be started). They go on editing notes;
every edit is stored as usual. When they look at Tools, the extension command says it is unavailable and why; using it
anyway gives the same reason and changes nothing.

**Why this priority**: It is the acceptance; a missing helper must not stop the music.

**Independent Test**: `backlog.cap_0272.ac01_edit_without_worker`, with a real sample extension whose worker is stopped.

**Acceptance Scenarios**:

1. **Given** an enabled extension whose worker process stopped, **When** the musician edits the score, **Then** the edit is
   stored as a new version and can be undone.
2. **Given** the same state, **When** the Tools menu is opened, **Then** the extension command names itself unavailable
   with the reason "its worker process stopped" and the way back ("enable it again in Tools > Extensions").
3. **Given** the same state, **When** the command is used, **Then** it is refused with that reason, no proposal is made and
   the score is unchanged.
4. **Given** an extension whose worker could not start (program missing or refused), **When** the Extensions window is
   open, **Then** its row says why, and the command says no extension is available.
5. **Given** the extension is enabled again with a working worker, **When** the menu is opened, **Then** the command is
   available again without a remark.

### Edge Cases

- No extension at all: the command says that none is enabled, as today; nothing about workers.
- Two extensions, one worker stopped: only that one is named unavailable; the other can still be used.
- The worker stops during a request: the request fails with the worker reason; nothing is written.
- A song opened read-only: edits are refused for that reason, not for the worker.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Score edits MUST succeed and be stored whatever the state of any worker process.
- **FR-002**: When an enabled extension's worker process is not running, the studio MUST name the extension command
  unavailable, with the reason and the way to bring it back, on the command and in the Extensions window.
- **FR-003**: Using the command then MUST be refused with the code `extension.worker_unavailable` and the same reason,
  and MUST change nothing.
- **FR-004**: An extension whose worker could not be started MUST show the reason in its row of the Extensions window.
- **FR-005**: The studio MUST NOT restart a worker, repeat a request, or use another extension, process or provider instead, by itself.
- **FR-006**: The remark MUST be text (not colour only) and be read by assistive technology.

### Key Entities

- **Worker state of an extension**: running, stopped (was running), or could not start (with its reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the worker stopped, 100% of the score edits in the test are stored as versions.
- **SC-002**: 100% of the refusals of the extension command while the worker is down carry a reason.
- **SC-003**: The score is identical before and after a refused extension command.

## Assumptions

- The worker protocol, the isolation rules and the sandbox (MG-096, MG-120, MG-2022) do not change.
- The test stops the worker process it started itself; no other process is touched.
- Depends on MG-120 (extensions) and MG-096 (sandbox), both done.
