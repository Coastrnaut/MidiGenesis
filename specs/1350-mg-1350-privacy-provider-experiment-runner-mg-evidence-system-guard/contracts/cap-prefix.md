# Contract: `mg_evidence cap-prefix` (MG-1350)

```text
mg_evidence cap-prefix --capped FILE --uncapped FILE [--json]
```

Both files are fullsong checkpoints written by `mg_real_run fullsong --checkpoint FILE`. The command reads only them.

## Order of checks (first failing one decides)

1. Usage: both options given once (exit 2 `evidence.usage.argument`).
2. Registered-input refusal of each path (`refusedPath`, exit 7 `evidence.refused.*`), before any read.
3. Read (exit 3 `evidence.io.read`); damaged line or no final line break (exit 7 `evidence.cap_prefix.damaged`).
4. No settings line, or a loop checkpoint (exit 7 `evidence.cap_prefix.unsupported`).
5. `paused` line, two settings lines, a key dispatched twice (exit 7 `evidence.cap_prefix.resumed`).
6. Settings differ outside `song_cap_usd`, `budget_profile_sha256` (exit 7 `evidence.cap_prefix.cell_mismatch`; the
   report names the differing field names only, never their values).
7. Capped run has no cap point (exit 7 `evidence.cap_prefix.no_cap_point`).
8. Uncapped run has fewer than `prefix` dispatches, or its own cap point is at or before `prefix` (exit 5
   `evidence.cap_prefix.longer`).
9. First position `i <= prefix` where key or digest differ (exit 5 `evidence.cap_prefix.differs`).
10. Otherwise exit 0.

## Text report

```text
cap-prefix: pass cap_point=4 cap_code=budget.over_allowance prefix=3 uncapped=7 mock=yes
cap-prefix: fail evidence.cap_prefix.differs position=2 key=verse#1 capped=<hex> uncapped=<hex> mock=yes
cap-prefix: refused evidence.cap_prefix.no_cap_point (the capped run did not stop on a cap)
```

`--json`: one object, schema `mg.evidence.cap_prefix/1`, fields as in data-model.md, canonical key order.

## Guarantees

Writes nothing; starts no program; reads no environment variable, credential or other file; no network. Never prints
a prompt, response, request id, key label or path (file base names only).
