# Implementation Plan: MG-1209 CLI auth preflight

**Branch**: `feat/mg-1205-1209-cli-adapter` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free rules in include/midigenesis/ai/claude_cli.h and src/ai/provider/claude_cli_preflight.cpp:
`isApiKeyVariable(name)`, `apiKeyVariables(parent, extra)` (sorted names), `cliAuthPreflight(parent, extra, cliVersion,
binarySha256)` returning a CliPreflight (ok/failure, auth mode, names, log line). The service layer
(src/qt/claude_cli.cpp) hashes the executable (cached by path, size, mtime; `cli.binary_unreadable`), calls the preflight
first inside `runClaudeCli` and returns `authMode`, `binarySha256` and `preflightLog` in CliRunResult; the provider's cell
record (MG-1208) falls back to those values. A source-scan test asserts no credential location string in the CLI backend
files.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (rules), Qt Core in mg_qtsupport (QCryptographicHash, QFileInfo)
**Storage**: none
**Testing**: `test_claude_cli_preflight` (Qt test, GUI-less) with planted environments and the fake; the MG-1206 invoker
test adjusted so its planted API-key variables are refused by the preflight and other credential names still filtered
**Target Platform**: all; Windows of record
**Constraints**: names only, never values; no credential file read; refusal before any start
**Scale/Scope**: 1 new Qt-free source, invoker edits, 1 test, 1 test edit

## Constitution Check

- II/III: no start when an API key could be used (no silent billing route). PASS.
- VII Privacy: names only; no credential store access (Q6). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/claude_cli.h        # + preflight declarations
src/ai/provider/claude_cli_preflight.cpp   # new (Qt-free)
include/midigenesis/qt/claude_cli.h        # CliRunResult + authMode, binarySha256, preflightLog; cliBinarySha256()
src/qt/claude_cli.cpp                      # preflight first; binary hash cache
src/qt/claude_cli_provider.cpp             # record falls back to run values
tests/qt/test_claude_cli_preflight.cpp     # new
tests/qt/test_claude_cli_invoker.cpp       # planted-variable case split
```

## Complexity Tracking

None.
