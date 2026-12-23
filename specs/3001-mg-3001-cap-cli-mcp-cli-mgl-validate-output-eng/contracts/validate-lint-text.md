# Contract: `midigenesis mgl validate <plan> --lint` text output (changes only)

Standard error: validation diagnostics, as today, except a `mgl.sem.duplicate_name` or `mgl.motif.duplicate_name`
diagnostic whose line also has a printed `lint.names.duplicate` finding.

Standard output, in order: lint findings (as today), skipped-rule lines, flags (as today), the summary line.

Skipped-rule lines, one per reason in first-appearance order:

```text
<file>: skipped <rule>: <reason>                          (one rule for this reason; today's form)
<file>: skipped <N> rules: <rule>, <rule>, ...: <reason>   (N >= 2, rules in the lint's order)
```

Summary (unchanged form): `lint <file> errors=E warnings=W notes=N`, E = error lines printed.

Message (all outputs): `duplicate harmony name '<name>'` (was `duplicate harmonie name '<name>'`).

Unchanged: `--json`, `--lint --json`, plain `mgl validate`, MCP `mgl_validate`, studio JSON reports, exit codes.
