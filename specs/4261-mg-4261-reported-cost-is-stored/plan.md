# Implementation Plan: A reported cost stands in the batch record

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`benchPart` gets the reported cost as a number that may be missing, instead of searching the send record at a place where Claude Code never put it. The runner reads the cost once and writes it in both places.

## Technical Context

C++20, Qt-free. Storage: `bench.estimate_usd` of `record.json`, an existing member of `mg.bench_cell/1` that may already be a number or null. No new format.

## Decisions

- The send record (`send_identity`) isn't changed: its bytes are evidence of what was sent.
- The value is checked in the runner, not in `benchPart`, so that there is one reading.

## Constitution Check

No network, no Qt in the core, old records untouched. Pass, also after the design.

## Project Structure

```text
include/midigenesis/ai/factory.h, src/ai/factory/factory_cells.cpp   benchPart
src/ai/factory/factory_run.cpp                                       one reading, two places
tests/core_standalone/factory_run_check.cpp                          six cases
docs/cli/README.md                                                   the sentence about older records
```

## How to check

`ctest --preset agent-ninja-release -R "core.factory_(run|cells)|factory_cells"`. Fault patches (not run): `4261-old-place.patch`, `4261-zero-for-missing.patch`, `4261-billed.patch` must turn `core.factory_run` red.
