# Research: MG-4745

Sources: the code at 59a1d5d98b and its tests; the documented error page of Claude Code as already used by MG-4047; the outside judge's report on 4cb6e1dc69. No run
was made and no file of Music's was opened.

## R1. Does today's code name the limit?

- Decision: yes for the shapes with a result line; two shapes are open (see the table in spec.md).
- Rationale: reading of claude_cli_stream.cpp and factory_run.cpp, and the named tests.
- What proves it: only tests with a pinned arm. For alias arms the rule was read, not tested; the first tasks close this.

## R2. When was the request surely refused?

- Decision: when nothing of a model follows Claude Code's own limit message or the rejected event. Without a result line, an event that reports extra usage doesn't count.
- Rationale: `readingFromStream` keeps the last rejection whatever else holds; extra usage can go on after it, and that answer is charged.
- Alternative: any rejected event. Refused: it calls a charged answer refused.
- Alternative: treat everything without a result line as uncertain. Refused: the cause is often known, and waiting is the right advice.

## R3. Why not refuse a rerun before the reset?

- Decision: advice only. A second login or a bought extension makes a rerun right before the reset.
- Alternative: a hold as for the session limit. Left to the owner as an open question.

## R4. Old records

- Decision: read the stored output at display time with today's reader and the arm of run.json, as MG-4119 does for safety stops.
- Rationale: one rule decides new and old; a second model, a void cell or an answer after the event excludes the note without rules of its own.
- Alternative: a correction file in the folder. Refused: not needed, and old folders of paid runs stay untouched.

## R5. Where the ended continuation gets its limit

- Decision: `out.limit`, filled from the cell's record of the stream (src/qt/factory_cli_route.cpp:117).
- Rationale: `stop()` in src/qt/claude_cli.cpp reads the rest of the output after ending the program, and the provider parses the whole of it.
- Alternative: the raw output. Refused: the Claude Code route leaves `rawStream` empty, so a core test that fills it proves nothing about the product.
