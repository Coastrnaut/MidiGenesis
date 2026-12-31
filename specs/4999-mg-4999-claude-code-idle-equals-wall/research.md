# Research: MG-4999

## R1. Equal limits instead of a measured idle limit
- Decision: idle = wall = 600 s (ruling 359).
- Rationale: the program keeps no arrival times (claude_cli.cpp:293-298), so a measured value cannot be had; with equal
  limits no measurement is needed (JPEND XII).
- Alternatives: a longer idle limit such as 300 s (rejected: no measured gap supports any value below the wall limit).

## R2. Where the change sits
- Decision: the shipped value in CliProgram; the route still passes prog.idleTimeoutMs, so the MG-4067 tests that set
  a short idle limit keep working.
- Rationale: MG-4848 owns the run loop; the loop stays as is.
- Alternatives: forcing idle = wall inside the route (breaks the MG-4067 tests' seam).

## R3. The waiting sentence
- Decision: reuse the factory's MG-4200 sentence, "Claude Code has written nothing for N min since its start. The
  request may have gone out; nothing is sent again by itself.", followed by "It goes on; press Stop to stop it."
- Rationale: the program's existing wording (lead: use an existing sentence where one fits).

## R4. Thread
- Decision: the run calls the notice on the send's worker thread; the window posts it to its own thread and drops it
  once the send has ended.

## R5. From the last output (2026-12-31)
- The stream begins with an init line right after the start (tests/fixtures/claude_cli/success.jsonl, first line), so "nothing since the start" is almost never true for 300 s.
- Decision: count from the last output (`everySilence`), in the studio's route only. R3's sentence loses "since its start".
