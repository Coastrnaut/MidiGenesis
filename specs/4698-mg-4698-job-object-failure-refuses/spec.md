# Feature Specification: A factory call whose job object cannot be made is refused before anything is sent

**Feature Branch**: `feat/mg-4698-4973-money-faults` (ledger id MG-4698, part 1 only; spec folder
`specs/4698-mg-4698-job-object-failure-refuses`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4698 part 1, item e of research sentence JPEND DD (`C:/GIT/MidiGenesis-tmp/research-r/JPEND/DD.md`, section
"MG-4698", and `DD.tsv` row 2). The sentence, verbatim: "If the call's job object can't be created or the program can't
join it, the program is ended before the request is written to it. The call is refused with code `cli.job_object`, counts
as not started and model not reached, and reads 'nothing was sent'. A factory run pauses and leaves the other songs
untouched. A program that had already ended by itself keeps its own result. Nothing is sent again by itself."

## Background (facts at integ/rolling c4f3744e99)

- The Claude Code runner marks a run as started as soon as the program has started (`src/qt/claude_cli.cpp:248`).
- When the run must end everything the program starts, the program is put into a job object right after its start. If
  making the job object, opening the program, setting the kill-on-close limit or joining it fails, the runner forgets the
  job object and goes on (`src/qt/claude_cli.cpp:260-271`). Nothing can then end the program and what it starts at the
  time limit or on a stop.
- The request is first written to the program after that block (`src/qt/claude_cli.cpp:281`).
- Only the song factory asks for the job object (`src/qt/factory_cli_route.cpp:43`). The studio route does not, so its
  call counter and proof budget are not touched by this feature.
- The factory takes "the program started" as "the model was reached" (`src/qt/factory_cli_route.cpp:106`), and a failure
  code it does not know falls to "other / failed" with no pause (`src/ai/factory/factory_run.cpp:337`).
- So a plain error returned after the start would count the model as reached and would let the run try every remaining
  song, each meeting the same fault.
- Off Windows the program gets its own process group in the child before the program itself runs; there is no job object
  and no step that can fail after the start.

## Clarifications

### Session 2026-12-25

Autonomous run (CLAUDE.md: never stop to ask); each answer is the recommended option, recorded as a reversible default.

- Q: Should a refused `cli.job_object` call pause the factory run or stop it? → A: Pause, as the research sentence says: the
  fault belongs to this computer at this moment, not to the account or the approved plan, and the person may fix it and
  rerun. A paused run sends nothing more by itself.
- Q: How does the runner tell "the program ended by itself" apart from "the job step failed"? → A: Right after a failed job
  step the runner looks, without waiting, whether the program has already ended. If it has, its own result is read as for
  any ended program; if it is still running, the runner ends it and refuses the call.
- Q: How long does the runner wait for the program it ended before it reports the refusal? → A: Up to 5 seconds. If the
  program has still not ended, the refusal is the same (`cli.job_object`, nothing was sent, not started) and its message
  adds that the program could not be ended; the request is never written in either case.
- Q: Which category does the factory record give the refused cell? → A: A category of its own, `job_object`, with outcome
  refused and action pause, so a reader of the record sees this fault apart from "other".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song whose call cannot be bounded is refused and the run pauses (Priority: P1)

A person runs a factory batch of 10 songs on Claude Code. On song 3 the call's job object cannot be made, or the
program cannot join it. The program is ended before the request is written to it. Song 3 reads "refused, nothing was
sent", the run pauses, and songs 4 to 10 are untouched. Nothing is sent again by itself.

**Why this priority**: This is the money fault. Today the call goes on without anything that can end it, and a naive
error after the start would count as "model reached" and walk through every remaining song.

**Independent Test**: A factory run of the fake program with a planted job failure on song 3 of 10: the cell record of
song 3, the run's status and the untouched records of songs 4 to 10 are read. The fake program writes down whether it got
a request.

**Acceptance Scenarios**:

1. **Given** a factory run of 10 songs on the fake program with a planted job failure on song 3, **When** the run reaches
   song 3, **Then** the call is refused with code `cli.job_object`, its message says "nothing was sent", the call counts as
   not started and the model as not reached, and the fake program received no request.
2. **Given** the same run, **When** song 3 is refused, **Then** the run pauses with song 3's next step naming the rerun
   command, and songs 4 to 10 have no attempt record.
3. **Given** the paused run, **When** the person starts the runner again, presses Enter or Esc, or restarts the program,
   **Then** song 3 is not sent again (a started runner goes on with songs 4 to 10, as after every pause); only
   `factory rerun` for song 3 sends it.
4. **Given** the planted job failure, **When** the call is refused, **Then** the started program is no longer running
   when the refusal is reported (the fake program ends at once; a program still running after 5 seconds is the case of
   FR-002, whose refusal says so).

---

### User Story 2 - A program that ended by itself keeps its own result (Priority: P2)

The program started and ended by itself at once, before it could be put into the job object. Joining fails only because
the program is gone. This is not a job failure: its real exit result is kept and read as today.

**Why this priority**: Without it a program that crashes at its start would be reported as "nothing was sent" with the
wrong code, and its own error would be lost.

**Independent Test**: The fake program in a mode that exits at once with a fixed code, on the factory route: the result
carries that exit code and the existing failure, never `cli.job_object`.

**Acceptance Scenarios**:

1. **Given** a fake program that exits at once with a fixed non-zero code, **When** the factory calls it, **Then** the
   result is the program's own (exited, that code, the existing failure code for it) and not `cli.job_object`.

---

### User Story 3 - Everything else is unchanged (Priority: P3)

The studio route, the API route and a factory call whose job object is made behave exactly as before. Off Windows
nothing changes.

**Why this priority**: A guard around money must not change the calls that work.

**Independent Test**: The existing Claude Code runner, factory and studio route tests pass unchanged.

**Acceptance Scenarios**:

1. **Given** a factory call whose job object is made, **When** it runs, **Then** its result, record and transcript are the
   same as before this feature.
2. **Given** a studio call (no job object asked for), **When** it runs, **Then** its result, call counter and proof budget
   are the same as before this feature.

### Edge Cases

- Killed before the program starts: nothing was sent (as today).
- Program started, job not yet joined, and the run is killed: the request is not written before the job step, so nothing
  was sent; the cell stays as the record written before the send left it (uncertain), and it is never sent again by
  itself.
- Killed between the job step and the write of the request: the same record, uncertain, never sent again by itself.
- The program ended by itself before the job step: its own result is kept (User Story 2).
- Full disk: the refusal's code and text are the same; whether the record can be stored is the existing record rule's
  concern.
- Two programs at once: each call makes its own unnamed job object; no name is shared.
- The planted failure is reachable only through the test seam on the test runner's fake program; a real run never sets
  it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a call asks for its program and everything it starts to be ended together, and making the job object,
  opening the started program, setting the kill-on-close limit or joining the program to it fails, the runner MUST look
  without waiting whether the program has already ended; if it has not, the runner MUST end the program before any part
  of the request is written to it and wait up to 5 seconds until it has ended.
- **FR-002**: Such a call MUST be refused with failure code `cli.job_object`, a message that contains "nothing was
  sent", and it MUST count as not started (so the model counts as not reached). If the program had still not ended after
  the 5 seconds, the refusal is the same and its message adds that the program could not be ended.
- **FR-003**: If the program had already ended by itself when the job step failed, the call MUST NOT be refused: its own
  exit result is read and reported exactly as for any program that ends.
- **FR-004**: The song factory MUST map `cli.job_object` to a refused cell (nothing was sent) of category `job_object`
  whose run pauses, with a next step that names the rerun command; the other songs of the run MUST NOT be tried.
- **FR-005**: A refused `cli.job_object` cell MUST NOT be sent again by itself; a restart of the runner, Enter, Esc or a
  restart of the program send nothing for it, and only `factory rerun` sends it (as for every refused cell). A runner
  the person starts again goes on with the songs that were not sent, as after every pause.
- **FR-006**: Calls that do not ask for the job object (the studio route), calls whose job object is made, and runs off
  Windows MUST behave exactly as before.
- **FR-007**: A test seam MUST let the test runner plant the job failure for one call of the fake program, and the fake
  program MUST write down whether it received a request, so the tests show that nothing was written to it. A real run
  never sets the seam.

### Key Entities

- **Call result**: whether the program started, how it ended, its exit code and its failure (kind, code, message).
- **Factory cell record**: per song attempt, the outcome (refused, uncertain, failed, replied), the category, the action
  (pause, stop or none) and the next step the person reads.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a planted job failure on song 3 of 10, songs 1 and 2 replied, song 3's one attempt record reads
  refused with `cli.job_object` and "nothing was sent", the run is paused, songs 4 to 10 have no attempt record, and the
  fake program received exactly 2 requests (songs 1 and 2) and 0 for songs 3 to 10.
- **SC-002**: A fake program that exits at once with a fixed code is reported with that code in 100% of runs and never as
  `cli.job_object`.
- **SC-003**: After the refusal, 0 sends of song 3 happen on a restart of the runner, on Enter or on Esc (a restarted
  runner sends songs 4 to 10 once each); 1 send of song 3 happens on `factory rerun` for song 3.
- **SC-004**: The existing Claude Code runner, factory route and studio route tests pass unchanged.
- **SC-005**: Each planted fault is caught: the old "go on without the job" path, a refusal that counts as started, a
  refusal reported after the request was written, a refusal of the program that ended by itself, and a factory mapping
  without the pause each turn at least one test red.

## Assumptions

- Tests use only the fake Claude Code program (`tests/tools/fake_claude_cli.cpp`), never Claude Code and never a live
  provider.
- The job step is Windows only. Off Windows the process group is set in the child before the program runs; this feature
  states that nothing changes there and adds no check for it.
- The record written before the send (MG-4047, MG-4369) stays the existing rule for a kill at any point; this feature
  adds no record of its own.
- Related work on the same runner: MG-4848 (`cli.ended_now` refusal before the start, on its own branch), MG-4562 (the
  transcript test seam, on its own branch) and MG-4749. They change other lines of the runner; the merge with them is
  checked with `git merge-tree` before this feature joins, and the refusal helper and the test seam style follow theirs.
- The other items of MG-4698 (cache store, quarantine, audio lease, pointer rollback, correction command, events flush)
  are not part of this feature (research DD.md section 6).
