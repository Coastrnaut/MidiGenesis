# Research: MG-4116

- **Decision**: keep the flag report in `CliOptionalSupport` (helpRead, missingRequired). **Rationale**: every path
  (studio, factory, mg_real_run) already carries `support` into the invocation, so the builder can check without new
  plumbing. **Alternatives**: a separate report object on each route (more plumbing, same effect).
- **Decision**: tool-only flags are `--mcp-config` and `--allowedTools`. **Rationale**: the builder passes them only
  when the call has an MCP config or allowed tools; `--strict-mcp-config` is always passed, so it is always required.
  **Alternatives**: a per-flag "when" column in the table (larger change to MG-1205's contract).
- **Decision**: studio refusal at prepare and at Send. **Rationale**: prepare makes the preview and comes before the
  consent question; Send may follow a program change. **Alternatives**: refusing when the backend is chosen (the person
  could not see why a later send fails).
- **Decision**: mg_real_run without `--cli-help` passes no optional flag. **Rationale**: an unchecked `--max-turns` on a
  CLI that lacks it fails the call; the parent already enforces the turn cap. **Alternatives**: require `--cli-help`
  (breaks existing lanes' commands).
