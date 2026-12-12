# Feature Specification: real_validation CLI checkpoint and resume (MG-1218)

**Feature Branch**: `feat/mg-1215-1219-rv-cli` (spec folder under `specs/1218-mg-1218-…`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1218 checkpoint/resume: resume a CLI lane without resending uncertain cells; attempt
numbering same as the API path." Gap analysis C4 (`rv-cli-checkpoint`): checkpoint per completed CLI loop or request;
a child that ended without a result is uncertain and never restarted; `resolve` decides. Owner Q4: a backend switch
only when the lane protocol names it, announced and logged, rerun as attempt 2 of the same cell.

## Clarifications

### Session 2026-12-11

Autonomous run: recommended defaults, recorded as reversible lead decisions.

- Q: What is the unit of a CLI checkpoint? → A: single-turn CLI requests use the existing `--checkpoint` replay (one
  answer per request, as on the API backend); a tool loop is one unit (one CLI process): a `loop_dispatch` line before
  the process starts and a `loop_answer` line (final text, stop reason, usage, tool calls with their inputs) or a
  `loop_failed` line after it ends. Within a loop the CLI is not turn-replayable.
- Q: How is a saved loop served on resume? → A: only to the same loop (same window or role key, same ordinal and the same
  request hash plus tool names); the recorded tool calls are re-run through the run's own handlers in order (so staged
  proposals and receipts are rebuilt offline) and the saved final text is returned; no process starts. A different hash
  is refused (`real.replay_diverged`), nothing served or started.
- Q: What happens to a loop dispatched without an answer? → A: it is uncertain: never restarted, the loop fails with
  `real.uncertain` (the window or role is recorded failed), a wire event `uncertain_not_resent` is written, and the
  other cells continue; the person decides later (`resolve` is an API-backend command; for CLI the decision is a new
  attempt).
- Q: How is the attempt numbered? → A: `--attempt N` (1..99, default 1) on fullsong and aisong for both backends,
  recorded on the result record (and on every CLI cell and usage row); a rerun of the same cell after a stop is attempt
  N+1 in a new out folder, with the earlier attempt's folder kept (the key-switch rule's numbering); mg_real_run never
  picks the number itself.
- Q: Can a checkpoint written by one backend be resumed by the other? → A: no: the checkpoint records its backend on its
  first line (`checkpoint_backend`); resuming with the other backend is refused (exit 2, `real.checkpoint_backend`),
  because a backend switch is a new attempt (owner Q4).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Resume a CLI run without resending (Priority: P1)

A CLI run stops part-way (a crash, a stop, a usage limit). The operator reruns the same command with the same
`--checkpoint`; completed loops are served from the checkpoint, loops that were running are not restarted, and the rest
run.

**Independent Test**: a mock tool_use run with a checkpoint; the checkpoint's last `loop_answer` removed (as after a
crash); the rerun starts no process for the uncertain loop or the answered ones.

**Acceptance Scenarios**:

1. **Given** a completed mock CLI tool_use run with `--checkpoint`, **When** it is rerun with the same checkpoint,
   **Then** every loop is served from the checkpoint (zero CLI processes), and the result equals the first run's.
2. **Given** a checkpoint whose first loop has `loop_dispatch` but no `loop_answer`, **When** the run is resumed,
   **Then** that loop is not started, fails with `real.uncertain`, the wire log has `uncertain_not_resent`, and the
   other loops are served.
3. **Given** a saved loop whose request differs, **When** resumed, **Then** `real.replay_diverged`, nothing started.

### User Story 2 - Attempt numbering (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `--attempt 2`, **When** a run ends, **Then** the result record, every CLI cell record and usage row say
   attempt 2.
2. **Given** `--attempt 0` or `100`, **When** parsed, **Then** exit 2.
3. **Given** a CLI checkpoint resumed with `--backend api` (or the reverse), **Then** exit 2 `real.checkpoint_backend`.

### Edge Cases

- A checkpoint without a `checkpoint_backend` line (written before this feature) counts as `api`; an API run resumes it
  unchanged and a CLI run refuses it.
- A torn last checkpoint line (crash while writing) is ignored, as on the API backend.
- A loop that failed before its process started (`loop_failed` with `before_start: true`) is not uncertain and may run
  again on resume.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: with `--checkpoint` and `--backend cli`, every tool loop writes `loop_dispatch` (key, ordinal, request
  hash) before its process starts and `loop_answer` or `loop_failed` (with `before_start`) after it ends.
- **FR-002**: on resume, a loop with a saved answer and the same request hash is served: the recorded tool calls re-run
  through the run's handlers in order and the saved text is returned; no process starts.
- **FR-003**: a loop dispatched in an earlier process without an answer (and not failed before start) is never
  restarted: it fails with `real.uncertain` and a wire event `uncertain_not_resent`.
- **FR-004**: a saved loop whose request hash differs fails with `real.replay_diverged`; nothing is served or started.
- **FR-005**: single-turn CLI requests use the existing `--checkpoint` replay unchanged.
- **FR-006**: `--attempt N` (1..99, default 1) on fullsong and aisong (both backends) is recorded on the result record,
  the CLI cell records and the usage rows.
- **FR-007**: the checkpoint's first line records `checkpoint_backend`; resuming with another backend exits 2
  (`real.checkpoint_backend`) before anything starts.
- **FR-008**: the result's `cli` block reports `loops_replayed`, `loops_uncertain`, `loops_refused`.

### Key Entities

- **Loop checkpoint lines**: `loop_dispatch`, `loop_answer`, `loop_failed` in the run's checkpoint file.

## Success Criteria *(mandatory)*

- **SC-001**: 0 CLI processes start for answered or uncertain loops on resume.
- **SC-002**: 100% of resumed answered loops return the saved text.

## Assumptions

- Tool handlers of the offered sets are deterministic over the same snapshot (they are read-only analysis or staged
  proposals over the job's snapshot), so re-running the recorded calls rebuilds the same staged state.
