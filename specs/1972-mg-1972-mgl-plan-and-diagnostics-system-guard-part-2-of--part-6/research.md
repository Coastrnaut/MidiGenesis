# Research: MG-1972

- Existing: `lint.register.engine_minimum` (src/mgl/lint.cpp `checkEngineRegisters`), opt-in through `mgl validate --lint`
  (src/cli/mgl_cli.cpp), Error, hint without an engine name.
- Decision: warning in validation via `checkArrangement`. Rationale: one validator serves CLI, editor, workspace, MCP
  `mgl_validate`. Alternative rejected: make the lint run by default (changes CLI output format and runs every lint rule).
- Decision: fit order fallbackChain then catalogue. Rationale: fallbackChain is the documented per-role order the compile
  already uses, so the named engine matches what a fallback would pick when it fits.
- Decision: severity warning. Rationale: refusing would change validity of old plans (versioning.md classes that as
  breaking).
