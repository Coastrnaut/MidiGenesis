# Contracts: MG-1953

## plan_check (client tool of the plan loop, strict, read-only)
Input `{"source": string (1..262144)}`. Result text: first line `valid` or `invalid (<n> errors)`, then one line per
diagnostic `line <n>: <rule>: <message>` (errors and warnings, validation order). is_error is false either way.

## Role record
Tool-loop provenance gains `calls_per_turn` (integer 1..7) only when the run's setting is not 8.

## midigenesis_mcp
A failed reply write (client closed stdout) logs `stdout closed; exiting` and exits 0; SIGPIPE never ends the process.

## Tests
- backlog.cap_0404.ac01_calls_per_turn_option (+ _planted)
- mcp.exit_on_closed_stdout (+ mcp.exit_on_closed_stdout_planted, stand-in mode closed-stdout-hang, WILL_FAIL via output)
- ai.plan_loop_stops_on_valid (+ ai.plan_loop_stops_on_valid_planted)
