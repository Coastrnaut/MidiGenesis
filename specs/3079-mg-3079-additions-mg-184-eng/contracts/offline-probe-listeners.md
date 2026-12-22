# Contract: offline-probe listener rule (MG-3079)

```text
mg_repo_check offline-probe watch [--allow-loopback|--deny-loopback] [--deny-listeners] [--expect-exit N] [--timeout S] -- CMD...
mg_repo_check offline-probe mcp-listeners --core-tests EXE --mcp EXE [--timeout S]
mg_repo_check offline-probe child connect PORT
```

- `--deny-listeners`: every listening TCP socket and every bound UDP socket of the watched tree is a violation; the record has
  `"deny_listeners": true`.
- `mcp-listeners` prints one `[ok|FAIL] <case> ...` line per case (mcp, planted, contrast, client) and ends with
  `mcp listeners: NONE (4 cases)` and exit 0, or `mcp listeners: FAILED (<case>: <reason>)` and exit 1; exit 2 when the observer is
  unavailable or a usage error.
- Smoke: the `mcp.end_to_end` command record has `"deny_listeners": true`; every other record is unchanged.
- `--self-test` gains cases `listener-rule/*`.
