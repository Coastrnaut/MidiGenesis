# Research: MG-5368

## R1. What was taken out, and what covers it now

Commit cf1b87619f (2026-12-15) took these out of CTest; their sources are still in tests/r6/pipeline/resume.

| Retired test | What it did | Now |
|---|---|---|
| `r6_journal_kill_points` (8 parts) | 60 stops at the first point of each kind and at drawn points; content root after the resume | all points: FR-001, FR-003 |
| `r6_journal_atomic` | stop inside each file; target whole or absent; temporary file removed; half-made entry folder removed | FR-007, story 3 |
| `r6_journal_torn_record` | half or damaged last record; damaged record in the middle | half record at every place, and a whole last one with a wrong checksum: FR-006. Damaged in the middle: `evidence.r7_run_all` |
| `r6_journal_resume` | finished entry reused; changed file runs its stage again; registry change; wrong options | FR-004, FR-005, FR-008. Registry change and options: `evidence.run_all_resume_rerun_all` |
| `r6_journal_reference` | made the shared root for the others | not needed |

Not taken over: "a finished run resumed takes over everything" and "`--test-no-verify` takes a changed file over". In the
first no work is at stake: at the last point here everything but the bundle is taken over, and the torn case of `evidence.r7_run_all` comes
close to it. The second is a test-only option.

## R2. Points

- **Decision**: read the list from the run itself (`--test-pause-file` with `--test-pause-at 0`).
- **Rationale**: `run-all` writes every point's name there. `Journal::append` names one before each record, `atomicWrite` one
  between the temporary file and the rename, the bundle one while packing. A new point is covered by itself.
- **Check of the list**: each stage needs its start and its end, and the journal must have as many records as there are such points.

## R3. Stand-in entry

- **Decision**: `--test-runner` starts the test program in the entry's place. It writes a small valid result and adds its entry's
  id to a list outside the run folder.
- **Rationale**: real entries took 15 to 20 s for one stop and resume (recorded times of the retired tests). They also couldn't
  tell how often an entry was started.
- **Alternatives considered**: counting "start" lines in run.log. That is the program's own word about itself.

## R4. Half a record

- **Decision**: the stopped run's journal gets the first half of the record that the uninterrupted run has at that place.
- **Rationale**: a stop inside `Journal::append` leaves just that. The program can't be paused inside one write.

## R5. An entry that is stopped while it works

- **Decision**: a stand-in that writes half a result, reports itself in the pause file and waits. It ends by itself after 60 s, so on a
  system where the kill doesn't reach it, nothing stays behind for long; it writes nothing after its report.

## R6. Before the plan is written

- **Finding**: since MG-4536 a resume without plan.json is refused (`evidence.refused.plan_unreadable`). A run stopped at its first
  two points can't be resumed; the operator starts a new folder. No entry has started, so nothing is lost. The tests hold
  this behaviour; reported to the lead.

## R7. Can the tests fail?

- The program is right today by reading, so the tests are expected to be green from the first run. No fault is planted in the program.
- Instead one case makes a second start right (a file of a finished entry was changed) and expects the count to show it (FR-008).
  In the same case the comparison of files must find a difference, so it can fail too.
