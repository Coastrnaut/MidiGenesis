# Research: MG-1205

## R1. Flags of the installed Claude Code (captured 2026-12-11)

- Decision: required flags = the 16 of FR-006; optional = `--max-turns`, `--effort`; forbidden = `--bare`.
- Evidence: one capture of `claude --help` on the build machine, Claude Code 2.1.332, 2026-12-11 ~17:05 EST, no prompt
  sent (the help text itself is not copied into the repository). Present: `-p, --print`, `--output-format`, `--verbose`,
  `--include-hook-events`, `--model`, `--tools`, `--allowedTools, --allowed-tools`, `--disallowedTools,
  --disallowed-tools`, `--strict-mcp-config`, `--mcp-config`, `--permission-mode` (choices include `dontAsk`),
  `--no-session-persistence`, `--setting-sources`, `--settings`, `--disable-slash-commands`, `--system-prompt`,
  `--effort` (low, medium, high, xhigh, max), `--json-schema`, `--max-budget-usd`, `--bare`, `--fallback-model`.
  Absent: `--max-turns`, `--system-prompt-file`, `--append-system-prompt-file`.
- Rationale: research amendment v2 section 3 requires `--max-turns`; since this version does not list it, it becomes
  optional: passed only when listed; otherwise the parent enforces the turn cap and the cell records
  `max_turns: not_controlled_by_cli`. The system prompt goes on the command line (`--system-prompt`), bounded in size by
  MG-1206.
- Alternatives: treat `--max-turns` as required (rejected: the check would fail on the installed version although the
  cap can be enforced by the parent); pass it anyway as a hidden flag (rejected: unverified behaviour).
- `--fallback-model` is never passed (a silent model switch); `--max-budget-usd` is not used (owner Q3: no dollar cap).

## R2. Whole-token matching

- Decision: a flag is present when found with a left boundary (line start, space, comma) and a right boundary (line end,
  space, comma, `=`, `<`, `[`).
- Rationale: avoids `--max-turns` matching `--max-turns-foo` and plain-language descriptions; aliases after a comma
  count.

## R3. Fake placement

- Decision: Qt-free program in `mg_core_tests`, started as `<mg_core_tests> fake_claude_cli <args>`.
- Rationale: the repository links every test program into three runners (tests/cmake/MidiGenesisTestRunners.cmake); the
  invoker (MG-1206) takes a program plus prefix arguments as a test seam, so the fake records only the arguments after
  the program name.
- Alternatives: a standalone executable (rejected: breaks the runner consolidation rule).

## R4. Stream-json fixture shapes

- Decision: hand-written lines in the documented shapes: `system/init` (session_id, model, tools, mcp_servers,
  plugins, apiKeySource, claude_code_version), `assistant` (message with id, model, content, stop_reason, usage),
  `user` (tool results), `result` (subtype, is_error, result, num_turns, session_id, total_cost_usd, usage, modelUsage,
  permission_denials, stop_reason). Key names are confirmed on the first dev-fixture cell (amendment v2 section 7).
