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
- `build_token: not a ticket name, skipped: <path>`: once per call and file; the line goes on
- `build_token: going on without the waiting line: <reason>`: once per call. The reason is that no ticket can be written in the
  folder

Rules, in the order of one look:

1. Renew this caller's ticket, if it has one. If that fails, the ticket keeps its place.
2. Count the earlier callers of the same line whose state is `w` and whose sign of life is at most 120 s old.
3. The critical-path folder tries the reserved token, whatever the count is.
4. Only when the count is 0: try the shared tokens.
5. No token: take or keep a ticket; a caller that ends here marks it as left.

Before the first look, a call takes over the oldest ticket of its own folder and line that was left, whose caller is gone (its lock
file is free), or that is older than 120 s.

The queue folder belongs to the wrapper. It holds `<...>.ticket` and `<id>.lock` files. A `.ticket` file with an unknown name is
skipped; it can be deleted at any time.
