# Contract: the `cli.job_object` refusal (MG-4698 part 1)

## Runner (Claude Code call with "end everything it starts", Windows)

1. Order of steps after the program has started: job step, then (only if it joined) the request on standard input.
2. If any part of the job step fails:
   - program already ended → no refusal; the call ends as any ended program (its exit code, the existing failure for it).
   - program still running → the runner ends it (waits up to 5 s), writes nothing to it, and returns:
     - started: false
     - end: refused
     - failure: kind unsupported, code `cli.job_object`, message
       `this computer could not start Claude Code in a way that lets the program end it safely. It was ended before the song was sent, so nothing was sent`
       and, when it had not ended after 5 s, ` (the program could not be ended)` appended.
3. Calls without "end everything it starts" (the studio route) and calls whose job step succeeds: unchanged.
4. Off Windows: unchanged.

## Song factory

- `cli.job_object` → outcome refused, category `job_object`, action pause, model not reached, next step
  `nothing was sent: this computer could not start Claude Code in a way that lets the program end it safely; then <rerun command>; factory run goes on with the cells that were not sent`.
- The run pauses after that cell; later cells are not tried. A refused cell is sent again only by `factory rerun`.

## Test seams (fake program only; a real run never sets them)

- Factory host options: `--fake-job-fail N` (song N: the job step fails while the program runs) and
  `--fake-job-fail-after-exit N` (song N: the runner waits up to 5 s for the program to end by itself, then the job step fails).
- Fake program: `FAKE_CLAUDE_MODE=exit_now:N` exits with N before it reads standard input.
