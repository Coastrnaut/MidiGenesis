# Feature Specification: MG-550 Startup/resume performance

**Feature Branch**: `550-mg-550-startup-resume-performance`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-550 Startup/resume performance: Measure open, recovery, large project and archive import latency. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Progress visible, cancellation safe; report actual p95 not promised speeds. Preserve existing functionality and approved Round 3 decisions."

**Context**: Opening a song workspace (`StudioDocument::attachWorkspace`) runs on the UI thread in one call: take the
project lock, open the database (with migration and a safety copy when the schema is older), read the head version,
scan the previous session for recovery, possibly record recovery marks, write the session-start checkpoint and start
the maintenance, writer and backup services. Nothing reports progress and nothing can be cancelled; for large songs the
head read alone takes seconds (MG-545/MG-548 measurements). Importing a large `.mgproj` or MIDI file is similar. The
portable archive import (MG-353) is not on this tree.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: What does "progress visible" mean for opening? → A: The open reports named phases in order (lock, database, head, recovery scan, recovery, session start, services) with a fraction; the studio shows them in a progress dialog that appears only if the open takes longer than 500 ms, plus the status text. Phases themselves still run on the UI thread (measured and reported); moving the open to a worker is out of scope.
- Q: What does "cancellation safe" mean? → A: The person can cancel until the session-start phase begins: a cancelled open writes nothing to the workspace (file bytes and hash unchanged, no checkpoint, no recovery mark), releases the project lock and leaves the document in legacy mode. After the session start has begun, cancel is no longer offered (the dialog says so).
- Q: Which latencies are measured? → A: Per MG-543 case (song160, notes100k, notes1m): open of a clean workspace with 30 versions, open after an unclean session (recovery scan and recovery marks), .mgproj import into a new workspace, SMF import (legacy), archive import as a new workspace (MG-354), each as p50/p95/max over 5 repetitions in fresh documents, with phase timings for the opens. Archive import keeps its own validated gates and gets no progress or cancel in this feature (reported as a limit).
- Q: Are targets asserted? → A: No speed target is promised; the report states measured values with host load; a checker validates structure and honesty labels.
- Q: Can opening a folder that holds no workspace yet (creation) or an older schema (upgrade) be cancelled? → A: Creation and a schema upgrade happen inside the Database phase; a cancel after that phase leaves the new (empty) workspace or the upgraded database (its verified MG-352 safety copy kept) - the "bytes unchanged" guarantee covers existing, current-schema workspaces, and cancelling during the Lock phase changes nothing in every case.
- Q: Where is the progress shown when the window starts with a workspace argument? → A: The same progress dialog, parented to the window; command-line tools are unchanged (no progress output).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person sees what the studio is doing while a big song opens (Priority: P1)

Opening a 1,000,000-note workspace shows the phase being worked on ("Reading the current version...") and how far the
open has come; the person is never left with an unexplained frozen window longer than the slowest single phase.

**Independent Test**: Open a large workspace with a progress observer: phases arrive in order, fractions increase to
1.0, each phase's duration is recorded.

### User Story 2 - Cancelling an open is safe (Priority: P1)

The person cancels during the head read or the recovery scan: nothing in the workspace changes, the lock is released
(another instance can open it writable), the studio stays usable.

**Independent Test**: Cancel at each cancellable phase: database file hash and checkpoint/revision counts unchanged,
lock file released, document not attached; a following open succeeds.

### User Story 3 - Measured, honest numbers (Priority: P1)

A benchmark reports open, recovery open, .mgproj import, SMF import and archive import latencies (p50/p95/max over 5
runs) per case with phase breakdown for opens, host metadata and load.

### Edge Cases

- Cancel after the session start began: refused (not offered).
- An open that fails (locked read-only, damaged file): progress ends with the error; nothing written.
- Very fast opens: the dialog does not flash (500 ms delay).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free open-phase model MUST name the phases in order with fractions and mark which phases may be cancelled (all before session start).
- **FR-002**: `StudioDocument::attachWorkspace` MUST accept an optional progress observer that receives each phase and can request cancellation; a cancellation before the session start MUST leave the workspace bytes unchanged, release the lock and return `doc.open.cancelled`.
- **FR-003**: The studio MUST show the open progress (phase text, fraction, Cancel while allowed) when an open takes longer than 500 ms.
- **FR-004**: `startup_resume_bench` MUST report per case: open, recovery open, .mgproj import, SMF import and archive import (p50/p95/max over 5 runs; phase timings for opens), with metadata and load; a checker validates it.

### Non-functional requirements

- **NFR-001**: Phase model in mg_core; no network; no new files in the workspace.
- **NFR-002**: Measurements reported as measured; no promised speeds.
- **NFR-003**: Existing open, recovery, lock and migration tests stay green.

### Non-goals

- Opening on a worker thread; progress or cancel for archive import; faster deserialization.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of cancellations before session start leave the database hash unchanged and the lock released.
- **SC-002**: Phases arrive in the documented order with non-decreasing fractions ending at 1.0 in every successful open.
- **SC-003**: The report covers 3 cases x 5 operations with p50/p95/max, and phase timings for the opens.

## Assumptions

- The phase boundaries already exist in `attachImpl`; progress is reported between them.
