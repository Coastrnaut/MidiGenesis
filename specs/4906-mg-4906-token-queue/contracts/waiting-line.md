# Contract: the waiting line of the build token wrapper (MG-4906)

The command line and the exit codes do not change:

| Exit code | Meaning |
|---|---|
| of the command | a token was taken and the command ran |
| 2 | asked without waiting (`-DMODE=try`): no token, or earlier callers in line |
| 3 | waited until the time limit (`-DMAX_WAIT`) |
| 4 | the command is refused, as before |

New texts on the output:

- `earlier callers are waiting for a <token kind> (<n> in line before this one)`: the reason, in both modes
- `build_token: going on without the waiting line: <reason>`: once per call. Reasons: `not a ticket name: <name>`,
  `no ticket can be written in <folder>`, `the ticket cannot be renamed: <error>`

Rules, in the order of one look:

1. Renew this caller's ticket, if it has one.
2. Count the earlier callers of the same line whose state is `w` and whose sign of life is at most 120 s old.
3. The critical-path folder tries the reserved token, whatever the count is.
4. Only when the count is 0: try the shared tokens.
5. No token: take or keep a ticket; a caller that ends here marks it as left.

The queue folder belongs to the wrapper. Nobody else puts files ending in `.ticket` there: an unknown name switches the line off
until it is removed.
