# Contract: mg_evidence CLI base (MG-906)

```
mg_evidence --help [--json]
mg_evidence --version --json
mg_evidence canon FILE [--form pretty|compact|compact-ascii] [--json]
```

- stdout is binary, LF only. Without `--json` a command prints its result alone (`pretty`; `canon` prints the requested
  form); with `--json` the result is wrapped in the envelope (data-model.md).
- Exit codes (R6-061): 0 done, 1 internal, 2 usage, 3 io, 5 validation, 7 refused. Usage errors: unknown command
  (`evidence.usage.command`), unknown option (`evidence.usage.option`), missing argument (`evidence.usage.argument`),
  unknown form (`evidence.usage.form`). `canon` on a missing file: 3 `evidence.io.read`; not JSON or an integer outside
  64-bit: 5 `evidence.validation.json` with the parser offset.
- Without `--json`, an error prints one line `error: <message>` on stderr and nothing on stdout.
- `--version --json` result: `{"tool": "mg_evidence", "version": "mg_evidence/1 (MG-906)"}`.
- Schemas: docs/cli/schema/evidence-envelope.schema.json, docs/cli/schema/evidence-help.schema.json.
- Later commands register in the same table and keep the envelope and exit table.
