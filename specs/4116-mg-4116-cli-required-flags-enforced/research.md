# Research: MG-4116

- **Decision**: keep the flag report in `CliOptionalSupport` (helpRead, missingRequired). **Rationale**: every path
  (studio, factory, mg_real_run) already carries `support` into the invocation, so the builder can check without new
  plumbing. **Alternatives**: a separate report object on each route (more plumbing, same effect).
- **Decision**: tool-only flags are `--mcp-config` and `--allowedTools`. **Rationale**: the builder passes them only
  when the call has an MCP config or allowed tools; `--strict-mcp-config` is always passed, so it is always required.
  **Alternatives**: a per-flag "when" column in the table (larger change to MG-1205's contract).
- **Decision** (2026-12-23): the report belongs to the program file's SHA-256. **Rationale**: the start computes that hash
  anyway and keeps it per path, size and time, so an unchanged file costs nothing; a path or a version text alone misses an
  update. A launcher script (`.cmd`, `.ps1`, `#!`) keeps its bytes when the program behind it changes, so its version is
  asked too. **Alternatives**: path, size and time only (a copy with kept times would pass); asking the help before every
  call (one more start per song).
- **Decision** (2026-12-23): a refusal in the middle of a factory run stops the run. **Rationale**: the next song would meet
  the same refusal; going on marked every song failed. **Alternatives**: a pause (the person must make a new plan for a
  new version in any case).
- **Decision** (2026-12-23): without a confirmed `--max-turns` the runner of a tool loop ends its own child at the budget.
  **Rationale**: Claude Code 2.1.355 does not list `--max-turns` in its help, so refusing would stop every tool cell.
  **Alternatives**: refuse tool cells without `--cli-help` (breaks the existing lanes' commands).
- **Known limit**: Claude Code's help says that a session started with `--no-session-persistence` cannot be resumed. The
  isolation flags always hold it, so the resumed final turn can work only with a stand-in. Not changed here.
- **Decision**: studio refusal at prepare and at Send. **Rationale**: prepare makes the preview and comes before the
  consent question; Send may follow a program change. **Alternatives**: refusing when the backend is chosen (the person
  could not see why a later send fails).
- **Decision**: mg_real_run without `--cli-help` passes no optional flag. **Rationale**: an unchecked `--max-turns` on a
  CLI that lacks it fails the call; the parent already enforces the turn cap. **Alternatives**: require `--cli-help`
  (breaks existing lanes' commands).
