# Data model: MG-4121

No stored data changes.

- **Lint answer** (MCP `mgl.lint`, schema unchanged): `ok`, `parseOk`, `errors`, `warnings`, `findings[]` {rule,
  severity, line, column, path, message, hint, track, section, theme}, `rulesSkipped[]`, optional `flags`.
  - New: each error of the plan check appears as a finding: rule = its code, severity "error", line, column, path,
    message, hint; track, section and theme empty. `errors` counts it; `ok` is false when any exists.
- **Validate answer** (MCP `mgl.validate`, unchanged): `ok`, `diagnostics[]`, optional `flags`.
- **Merge grant** (launch option): at most one `--grant-merge BRANCH`; BRANCH exists in the workspace and is not
  archived.
