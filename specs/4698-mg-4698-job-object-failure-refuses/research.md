# Research: job object failure refuses the call (MG-4698 part 1)

Facts at integ/rolling c4f3744e99. Source sentence: `C:/GIT/MidiGenesis-tmp/research-r/JPEND/DD.md`, MG-4698 item e.

## R1. Where may the runner refuse without sending?

- **Decision**: In the job block, after `p.start()` and before the first `p.write` (claude_cli.cpp:260-281).
- **Rationale**: The request reaches the program only through standard input, written first at :281. Ending the program
  before that line means none of the request was sent. The program can still have done its own start-up work (the CLI
  starts its helpers much later, per the comment at :254-255), which sends no request.
- **Alternatives considered**: Refusing before `p.start()` (not possible: the job needs a started process); making the
  job before the start and starting the process suspended (needs a different start path than QProcess gives; larger change,
  rejected for this money fix).

## R2. Program ended by itself vs job failure

- **Decision**: On a failed job step, `p.state() == QProcess::NotRunning || p.waitForFinished(0)` (no wait) tells that
  the program has ended; then the normal read path runs and keeps its own exit result.
- **Rationale**: Joining a job fails for a process that has already exited, and that is no job fault: its own error is
  the useful one (research DD.md section 4, "program had already ended by itself").
- **Alternatives considered**: Inspecting the Win32 error code (ERROR_ACCESS_DENIED etc.): not specific to "exited" and
  differs between steps; rejected.

## R3. Ending the child and the wait

- **Decision**: `p.kill()` then `p.waitForFinished(5000)`. Without a job only the child itself can be ended; it has
  started nothing yet at this point (R1).
- **Rationale**: Clarification Q3 (5 s). The fake program ends at once on a kill.

## R4. Counting as not started

- **Decision**: Set `r.started = false` and return through the existing `refused(std::move(r), FailureKind::Unsupported,
  "cli.job_object", ...)` helper (claude_cli.cpp:133), the same helper MG-4848 uses for `cli.ended_now`.
- **Rationale**: The factory route reads `lastStarted()` (from `CliRunResult::started`) as "model reached"
  (factory_cli_route.cpp:106); with `false` the cell is "not reached". `FailureKind::Unsupported` is the kind of the other
  "this computer cannot run it" refusals (`cli.start_failed`, `cli.binary_unreadable`), so no retry rule treats it as a rate
  limit. The `Running` counter (MG-4279) is a scope guard and ends with the return.
- **Check**: `refused()` sets `r.end = CliRunEnd::Refused`; `r.elapsedMs` stays as it is set there.

## R5. The factory mapping

- **Decision**: In `classifyFailure` next to `factory.argv_mismatch` (factory_run.cpp:319): `cli.job_object` →
  `{"job_object", "refused", "pause", "nothing was sent: this computer could not put Claude Code into a job that can end it; " + again}`.
- **Rationale**: Clarification Q1 (pause) and Q4 (own category). Today the code falls through to `{"other", "failed", ""}`
  at :337 with no pause, so every remaining song meets the same fault.
- **Existing rules reused**: a refused cell stays open and is sent again only by `factory rerun` (MG-4047); a paused run
  sends nothing by itself.

## R6. Test seam

- **Decision**: `ClaudeCliConfig::testJobFail` (0 none, 1 the job step reports failure while the program runs, 2 the
  runner first waits up to 5 s for the program to end by itself and then reports the step failed). The factory route sets
  it only when `f_.program.fake` and the attempt folder's cell number equals `testJobFailCell` (from the host options
  `--fake-job-fail N` and `--fake-job-fail-after-exit N`).
- **Rationale**: The same pattern as MG-4574's `testExtraArgs` (factory_cli_route.cpp:53) and MG-4562's
  `testTranscriptFail`: reachable only through the fake program. Keyed to the cell number so song 3 of 10 is chosen
  exactly, and a `factory rerun` without the option sends normally.
- **Alternatives considered**: An environment variable read by the runner (would reach real runs; rejected).

## R7. Proving that nothing was written

- **Decision**: The fake program appends one line per start to `FAKE_CLAUDE_COUNT` before reading standard input and
  writes `FAKE_CLAUDE_RECORD` (with `stdin_bytes`) only after standard input has ended (fake_claude_cli.cpp:317-345).
  The host does not pass `FAKE_CLAUDE_COUNT` to sends (factory_host.cpp:61-63) and its tests count usage starts in it, so a
  new `FAKE_CLAUDE_REQUESTS` file gets `start` per start and `request <sha>` per request read to its end: a refused call
  leaves a `start` with no `request`. A new mode `FAKE_CLAUDE_MODE=exit_now:N` exits with N before
  reading standard input, for the "ended by itself" case.
- **Rationale**: Tests use only the fake program, never Claude Code (lead's brief).

## R8. Off Windows

- **Decision**: No change. The child sets its own process group before the program runs (`setpgid` in the child
  modifier, claude_cli.cpp:236-238); there is no step after the start that can fail in the same way. The tests of this
  feature run on Windows only; elsewhere they are not registered.

## R9. Related branches

- See plan.md "Agreement with related branches": MG-4848, MG-4562 and MG-4749 merge cleanly into the base (only the
  generated `tests/test-audit.tsv` conflicts on MG-4562). Rechecked after implementation.
