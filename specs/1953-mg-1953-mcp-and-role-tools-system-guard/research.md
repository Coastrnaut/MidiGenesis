# Research: MG-1953

- Decision: reuse MG-174's `maxToolCallsPerTurn` and its `tool.too_many_calls` refusal; add only the per-run setting.
  Rationale: the refusal already happens before any handler of the turn runs. Alternative: a new refusal code (rejected:
  AC-1 says "its code").
- Decision: record `calls_per_turn` only when not 8. Rationale: default records and goldens unchanged (MG-832/MG-1141
  convention "absent when default"). Alternative: always record (rejected: changes every tool-loop record).
- Decision: SIGPIPE ignored in `midigenesis_mcp` on POSIX. Rationale: the default action kills the process, so a closed
  output pipe is a crash; with it ignored, `fwrite` fails with EPIPE and the existing path returns 0. Windows reports
  ERROR_NO_DATA as a write error already.
- Decision: the process check closes the parent's read end right after start (harness `RunSpec::closeStdout`), then
  writes `initialize` and keeps input open. Rationale: proves exit on closed output, not on end of input.
- Decision: the stop hook is a generic `ToolLoopOptions::stopAfterTool(call, outcome)` predicate evaluated after the
  turn's handlers; the loop returns ok with `stoppedByTool` and text from the hook's owner. Alternative: special-case a
  tool name in the loop (rejected: couples the loop to MGL).
- Decision: plan check = `mgl::checkPlan` (same as `mgl validate`). Message `line <n>: <rule>: <message>`, rule = the
  diagnostic code.
