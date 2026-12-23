# Research: MG-4433

## R1. Where the bad order comes from

- Decision: treat the stream (the program's standard output) and the bridge (a local socket) as two channels with no
  order between them.
- Rationale: the invoker reads standard output and then serves the bridge (cli_tool_loop.cpp, the MG-4116 loop: `drain`,
  `waitForReadyRead(0)`, `drain`, `pump`). Bytes the child wrote to its standard output before its tool call can still be
  on their way when the call is readable on the socket, so reading "everything that has arrived" first does not order the
  two. The log of 2026-12-23 (mg4369-tests-3.log) shows the result under load: 2 tool calls run with a budget of 1. Run alone,
  the same binary passed 3 of 3.
- Alternatives considered: read standard output longer before each pump (a wait, still luck); RUN_SERIAL for the test (hides
  the fault, the product keeps it); ask Claude Code to keep the limit (not confirmed by every help, MG-4116).

## R2. How a call is linked to its tool use

- Decision: by count, in order: the n-th call or refused tool on the bridge belongs to the n-th distinct tool use the
  stream has shown within the budget.
- Rationale: the bridge's message holds the bridge's own JSON-RPC id and the tool's name and input, not the stream's tool
  use id; the count is the link both sides have. Only the bridge's tools are offered (Claude Code's own tools are off), so
  every tool use belongs to a call or a refusal. Distinct ids are counted, so a tool use repeated on two lines counts once.
- Alternatives considered: match by name and input (two equal calls in one turn would be ambiguous); pass the tool use id
  through the bridge (Claude Code does not give it to an MCP server).

## R3. What the host server does with a held call

- Decision: the server asks a hold question for each complete line before it answers it; a held line stays first in its
  buffer, unanswered, and the next poll asks again. Lines after it wait behind it (the bridge sends one call at a time).
- Rationale: nothing is answered twice and nothing is dropped while the program runs; when the runner ends the program,
  the socket closes and the held line is never answered.
- Alternatives considered: answer with an error (Claude Code could go on to another call; the turn would differ from the
  API loop); drop the line (the bridge would wait for an answer that never comes).

## R4. How the test forces the order

- Decision: the stand-in, with MG_FAKE_CLAUDE_CALL_FIRST=<ms> (the test uses 3000), keeps its stream lines back during the
  turns; for each tool call it sends the call, waits that long for the answer, writes the held-back lines, then waits for the
  answer as usual. The end of the session (the final lines) is written as before.
- Rationale: the call reaches the runner before the lines every time. A runner without the hold answers within the wait
  (the call runs before its line; with a budget of 1 the second call runs, the fault); a runner with the hold answers
  after the lines, or never when the lines end the budget. `calls_held` above 0 proves that the order was forced.
- Alternatives considered: slow the runner (load, luck); a new fixture script (the setting works with every existing
  script, so long.json and three_turn.json are reused).

## R5. Claude Code's own order

- Decision (assumption): Claude Code's print mode writes an assistant message with its tool use before it runs the tool.
- Rationale: the stream shows a tool use and then its result in a user message; the tool runs between them. If a version
  ever runs the tool first, its calls are held until the wall-clock limit: nothing runs past the limit, the run fails as
  `cli.timeout`, and that is visible in the record.
