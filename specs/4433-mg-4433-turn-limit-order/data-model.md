# Data Model: MG-4433

## Shown tool use

- What: a tool use in Claude Code's stream (a `tool_use` block of an assistant line), counted once per distinct id.
- Counted only while the turn limit has not been reached: an assistant line that starts a turn after the budget's last turn
  ends the program and its tool uses are not counted.
- Kept by the turn limit of one loop (in memory, for that one program run).

## Bridge call

- What: a message on the bridge with op `call` (a tool to run) or `refused` (an unlisted tool, nothing run). The op `list`
  (the tool list at the bridge's start) is not a call.
- Served in arrival order. The n-th bridge call may be answered only when shown tool uses >= n.

States of a bridge call:

```text
arrived --(shown tool uses >= n)--> served (answered once, run once if op call)
arrived --(not yet shown)--------> held --(shown later)--> served
                                   held --(the runner ends the program)--> never answered, never run
                                   held --(wall-clock limit)-------------> never answered, never run (cli.timeout)
```

## Loop record (one new field)

- `calls_held`: integer >= 0, the number of bridge calls that were held at least once in this loop. 0 when every call arrived after its
  line (mostly so in the usual order, not always under load), and always 0 when Claude Code keeps the limit itself
  (`max_turns_control` `passed`). Every other field is unchanged
  (specs/1212-mg-1212-cli-tool-loop-runner/contracts/cli-loop-record.md).
