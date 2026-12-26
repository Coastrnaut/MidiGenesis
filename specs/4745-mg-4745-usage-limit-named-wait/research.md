# Research: MG-4745

Sources: the code at 59a1d5d98b and its tests; the documented error page of Claude Code as already used by MG-4047. No run was made and no file of Music's was opened.

## R1. Does today's code name the limit?

- Decision: yes for the two shapes with a result line; three shapes are open (see the table in spec.md).
- Rationale: reading of claude_cli_stream.cpp and factory_run.cpp, and the named tests.
- What proves it: only tests with a pinned arm. For alias arms the rule was read, not tested; the first task closes this.

## R2. Can a refused continuation be told from a processed one?

- Decision: Claude Code's own message with its error mark, or a rejected event, means that this request was refused. Answers before it were processed.
- Alternative: treat everything without a result line as uncertain. Refused: the cause is known, and waiting is the right advice.

## R3. Why not refuse a rerun before the reset?

- Decision: advice only. A second login or a bought extension makes a rerun right before the reset.
- Alternative: a hold as for the session limit. Left to the owner as an open question.

## R4. Old records

- Decision: read the stored stream at display time, as MG-4119 does.
- Alternative: a correction file in the folder. Refused: not needed, and old folders of paid runs stay untouched.
