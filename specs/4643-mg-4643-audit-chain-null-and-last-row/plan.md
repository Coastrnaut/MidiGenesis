# Implementation Plan: The audit check reports a cleared chain and a removed row

**Branch**: `fix/closeout-4536-4643` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4643-mg-4643-audit-chain-null-and-last-row/spec.md`

## Summary

`verifyAuditChain` skips rows without a chain value until the first chained row, so a song whose chain values were all
emptied reads as intact, and nothing knows of a removed last row. Each row is written in one transaction with an event
`provider.audit.build` that names its number (MG-2609). `midigenesis_ws validate` already reads both. The check now takes
these build records as witnesses: a named row must be there once and must have a chain value.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)

**Primary Dependencies**: mg_core (Qt-free workspace code), mg_ws_cli; Qt Sql in the test only

**Storage**: unchanged; `provider_audit` rows and `events` rows of the song's database are read

**Testing**: `test_ws_cli_audit_chain` (Qt test through `mg::wscli::run`), `mg4207_session_record_check`

**Target Platform**: Windows x64 (record platform); Linux and macOS build the same code

**Project Type**: core library and command line tool

**Performance Goals**: none; one pass over the rows and the named numbers

**Constraints**: offline, read only, no schema change, Qt-free core, no provider

**Scale/Scope**: provider_audit.h and .cpp, the validate command, one test program, one line of the CLI guide

## Constitution Check

- I, II: C++ in the Qt-free core; no new dependency. PASS
- III: nothing is sent; no provider, key or consent path is touched. PASS
- V: each fault is planted in a real song file; a plant shows the tests red without the witness. PASS
- VI: the contract states what the chain can't show (FR-007). PASS
- VII: no prompt text or key is read or printed. PASS

After the design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4643-mg-4643-audit-chain-null-and-last-row/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/audit-chain-witness.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/provider_audit.h      # AuditBuilds.repeated; verifyAuditChain(rows, builds)
src/workspace/provider_audit.cpp                    # the check and the reading of the build records
src/cli_ws/ws_cli.cpp                               # validate: builds passed, the "unchecked" line
tests/workspace_qt/test_ws_cli_audit_chain.cpp      # planted edits and honest songs
tests/core_standalone/mg4207_session_record_check.cpp  # the in-memory store after a deletion
docs/cli/README.md                                  # the validate row
```

**Structure Decision**: the check stays one function in the core; the command only passes what it already reads.

## Complexity Tracking

No constitution violation.
