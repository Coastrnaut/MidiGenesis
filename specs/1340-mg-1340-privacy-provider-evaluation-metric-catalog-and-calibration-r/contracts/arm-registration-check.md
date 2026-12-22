# Contract: `mg_evidence arm-registration check` (MG-1340)

```
mg_evidence arm-registration check --registration FILE --dry-run FILE [--out FILE] [--json]
```

- Reads exactly the two named files; writes only `--out` (atomic replace) and standard output.
- Starts no program, opens no network connection, reads no environment variable or credential.
- Output: the check report (data-model.md) on standard output with `--json`; otherwise one line
  `arm registration accepted: <n> briefs x <k> plans, worst <usd> USD, cap <usd> USD` or
  `arm registration refused: <code>[, <code>...]` followed by one line per reason.

| Exit | Meaning |
|---|---|
| 0 | accepted |
| 2 | usage (`evidence.usage.argument`: a required option missing) |
| 3 | unreadable input (`evidence.io.read`) or malformed record (`evidence.arm_registration.malformed`) |
| 7 | refused (`evidence.arm_registration.<rule>`, rules R1..R13) |

Schemas: input `mg.evidence.arm_registration/1` (new), `mg.real.dry_run/1` (existing, read only); output
`mg.evidence.arm_registration_check/1` (new).
