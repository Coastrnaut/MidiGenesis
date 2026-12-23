# Contract: the order rule of the tool loop (MG-4433)

Applies when the runner keeps the turn limit itself (`max_turns_control` is `enforced_by_parent`).

1. The runner answers the n-th bridge call (op `call` or `refused`) only when the stream has shown at least n distinct tool
   uses within the budget. The op `list` is answered at once.
2. A call that may not be answered yet is held: not answered, not run, not dropped. The runner goes on reading the stream.
3. When the stream reaches the end of the budget, the runner ends the program; a held call is never answered and never run.
4. When the run's wall-clock limit ends the program, a held call is never answered and never run; the record says `stop`
   `timeout`, failure `cli.timeout`. The bridge is not served again after that kill, even when the last lines read after
   it show more tool uses.
5. The loop record holds `calls_held` (integer, >= 0): how many bridge calls were held at least once.

When Claude Code keeps the limit itself (`max_turns_control` `passed`), rules 1 to 4 do not apply and `calls_held` is 0.

## The stand-in's setting (tests only)

`MG_FAKE_CLAUDE_CALL_FIRST=<ms>` (a positive whole number; the test uses 3000) in the environment of
`cli_bridge_fake_claude`: during the scripted turns it keeps its stream lines back; for each tool call it sends the call on
the bridge, waits up to <ms> milliseconds for the answer, writes the held-back lines, then waits for the answer as usual. The lines after the last turn are written as before. Unset, empty or not a
positive number: the stand-in behaves as before.
