# Research: MG-3769 factory CLI automatic usage reader

## R1. Where the reading enters the runner

- **Decision**: fill `RunOptions::usage` (MG-3668 seam, src/ai/factory/factory_run.cpp). The runner already calls it
  before each send (under the start lock, stamping the per-send sequence) and after each send (settlement), treats an
  empty result as `factory.usage_unknown` / `factory.usage_unsettled`, and applies the 79% weekly stop and the arm's
  five-hour pause in `checkUsage`.
- **Rationale**: no guard logic is added or copied, so FR-003 holds by construction.
- **Alternatives**: writing usage.json from the reader before each send (the GUI's pattern) was rejected: a written
  typed reading cannot settle a budget and would mislabel the source as `entered`.

## R2. How the report is run

- **Decision**: reuse `mg::qt::CliStudioRoute::readUsage` with a route object whose program is the factory's program
  and whose data folder is the run folder (interleave: `--out`).
- **Rationale**: it already uses `usageReportArgs()` (isolation flags, never `--bare`), `buildCliEnvironment` with the
  program's test settings (the same child environment as the factory route's sends), refuses `cli.usage.api_key_set`
  before any start, closes standard input, stops at the time limit and kills the child, and writes one
  `mg.cli_usage_reading/1` line without the report text (FR-005, FR-008).
- **Alternatives**: a second QProcess runner in src/cli_ws (duplicate rules, drift risk); a Qt-free process start (none
  exists in the core).

## R3. Credentials (FR-006)

- **Decision**: the reader reads only the child's standard output; the host code opens no file except the usage log it
  appends to. Test: a fake HOME, USERPROFILE and APPDATA holding `.claude/.credentials.json` with a canary text; after
  a run with the flag, the canary appears in no output, log or record, and the file's bytes and modification time are
  unchanged.
- **Rationale**: owner hard rule (CLAUDE.md, reconfirmed through the PM).

## R4. Program for the reader

- **Decision**: with `--fake-claude PROGRAM`, the fake with prefix `fake_claude_cli` and its test settings
  (FAKE_CLAUDE_FIXTURE, MODE, RECORD, CHILD_PID and the planted-report FAKE_CLAUDE_USAGE_FIXTURE, FAKE_CLAUDE_USAGE_EXIT);
  otherwise `CliStudioRoute::findProgram(--claude)`, resolved lazily at the first reading. A missing program is a
  failed reading (pause), never a fallback.
- **Rationale**: plan and dry-run with the flag start nothing; the send route still checks the version against the arm.

## R5. Concurrency

- **Decision**: one mutex around each reading (FR-009). The runner calls the seam from several workers for settlement.

## R6. Record labelling

- **Decision**: the reader's reading gets source `reader` (usage_source in the record, clarification 2), and the
  runner sets source_documented false for it (owner decision 218: the usage report text is undocumented).
