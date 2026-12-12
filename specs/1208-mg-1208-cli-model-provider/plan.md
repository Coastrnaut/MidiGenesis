# Implementation Plan: MG-1208 CLI model provider

**Branch**: `feat/mg-1205-1209-cli-adapter` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`ClaudeCodeCliProvider` (include/midigenesis/qt/claude_cli.h, src/qt/claude_cli_provider.cpp) implements
`mg::ai::ModelProvider` over `runClaudeCli` (MG-1206) and `parseCliStream` (MG-1207): single-turn check, embedded
consent check, pinned-model check, one bounded run, parse, cell record (`cliCellRecordJson`, schema
`mg.claude_cli.cell_record/1`). The provider factory gains `std::optional<ClaudeCodeCliConfig> claudeCli` and entry point
`ExperimentCli` ("experiment_cli"); the CLI is refused for other entry points (`factory.cli_entry`) and with key ring,
accounts or payload approval (`factory.cli_options`); the chain is not billable per token; `previewPayload` returns a
CLI preview. The architecture rule `provider-adapter-factory-only` adds `ClaudeCodeCliProvider` and allows
src/qt/claude_cli_provider.cpp (definition) besides the factory.

## Technical Context

**Language/Version**: C++20, CMake 3.28+
**Primary Dependencies**: mg_qtsupport (QProcess runner MG-1206, provider factory), mg_core (parser MG-1207)
**Storage**: transcript file only, in the caller's run folder (Q7)
**Testing**: `test_claude_cli_provider` (Qt test, GUI-less) against the fake claude; existing `test_provider_factory*`
and `governance.*` architecture checks as touched-area tests
**Target Platform**: Windows of record; Linux/macOS compile
**Project Type**: library (service layer)
**Performance Goals**: none beyond the run limits
**Constraints**: CLI only on `experiment_cli`/`test`; no automatic resend; no reply/prompt text in records; Qt stays out
of mg_core
**Scale/Scope**: header additions, 1 new source, factory edits (about 40 lines), 1 rule edit, 1 test

## Constitution Check

- II Offline default: nothing runs until an experiment lane builds a CLI chain with consent (Q2). PASS.
- III Safe integrations: same validation, audit, privacy, budget and consent layers; no silent switch (Q4). PASS.
- VI Honest evidence: `isMock` from the configuration; records carry backend/arm cli and CLI version (Q5). PASS.
- VII Privacy: no credentials read (Q6); transcripts only to out/ with hashes (Q7). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/claude_cli.h             # + ClaudeCodeCliConfig, ClaudeCodeCliProvider, cliCellRecordJson
src/qt/claude_cli_provider.cpp                  # new
include/midigenesis/qt/provider_factory.h       # + ExperimentCli, claudeCli option, cli config in AdapterSpec/chain
src/qt/provider_factory.cpp                     # third adapter choice, refusals, preview
docs/architecture/dependency-rules.json         # factory-only rule covers the CLI provider
tests/qt/test_claude_cli_provider.cpp           # new
```

## Complexity Tracking

None.
