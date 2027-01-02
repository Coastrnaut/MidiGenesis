# Implementation Plan: A reported cost stands in the batch record

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`benchPart` gets the reported cost as a number that may be missing, instead of searching the send record at a place where Claude Code never put it (`send_identity.cell.cost_estimate_usd`; the figure is in its `stream`). The runner reads the cost once and writes it in both places. The code exists (commits 644cb6f756 and 3e7b7536d0).

## Technical Context

**Language/Version**: C++20, Qt-free core library

**Primary Dependencies**: none new

**Storage**: `bench.estimate_usd` in `record.json`, an existing entry of `mg.bench_cell/1` that may already be a number or null; no new format

**Testing**: CTest, `core.factory_run` and `core.factory_cells`

**Target Platform**: Windows x64 (record); Linux and macOS build the same source

**Project Type**: desktop app with a command line

**Performance Goals**: none

**Constraints**: no change to `send_identity`; no live call in a test

**Scale/Scope**: one parameter, one reading

## Research (Phase 0; kept here, the feature is small)

- **Decision**: the send record (`send_identity`) isn't changed. **Why**: its bytes are evidence of what was sent. **Alternative**: write the cost where `benchPart` looked for it.
- **Decision**: the value is checked in the runner, not in `benchPart`. **Why**: one reading for both places. **Alternative**: two checks that can drift apart.
- **Decision**: no repair of old records. **Why**: a stored record is evidence too. **Alternative**: fill it in while reading; then the list and the file would differ.

## Design (Phase 1; kept here)

| `cost_usd_eq` | `bench.estimate_usd` | When |
|---|---|---|
| the number | the same number | the answer names a usable cost, 0 included |
| null | null | none, not finite or below 0 |
| 0 | null | the song was never sent |
| missing | null | the record as written before the send |

Readers of `cost_usd_eq`: `factory_guards.cpp`, `factory_run.cpp`, `factory_accepted_cost.cpp`, `factory_run_page.cpp`. Reader of `estimate_usd`: only the form check in `factory_cells.cpp`, which accepts a number or null.

## Constitution Check

II: no network, no Qt in the core. V: an ordinary test, and fault patches because it is about money. VII: old records untouched. Pass before and after the design; no exception needed.

## Project Structure

```text
include/midigenesis/ai/factory.h, src/ai/factory/factory_cells.cpp   benchPart
src/ai/factory/factory_run.cpp                                       one reading, two places
tests/core_standalone/factory_run_check.cpp                          six cases and benchPart for Claude Code
docs/cli/README.md                                                   the sentence about older records (commit 296ba24b57, reverted until the owner's yes, ruling 666)
```

## How to check

`ctest --preset agent-ninja-release -R "core.factory_(run|cells)$"`; expected: green. Fault patches, not run, in `MidiGenesis-tmp/closeout/plants-small/`: `4261-old-place.patch`, `4261-zero-for-missing.patch`, `4261-billed.patch`; each must turn `core.factory_run` red.
