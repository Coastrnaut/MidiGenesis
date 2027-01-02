# Implementation Plan: The Run page's Cost column

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`FactoryRunPage::refresh` reads `cost_usd_eq` of the attempt record through one small function. The runner adds the two cached counts to the record's `usage` part.

## Technical Context

C++20, Qt 6 Widgets for the page; the runner is Qt-free. Storage: two optional numbers in `record.json` (`cache_creation_input_tokens`, `cache_read_input_tokens`), written only when above 0, so that other records keep their bytes.

## Decisions

- "unknown" instead of an empty field: an empty field would look like "nothing to pay". The word is already on the page.
- The old name `cost_usd` and the object `cost` are no longer read: no version of the runner wrote them.

## Constitution Check

Qt stays out of the core, no network, no attribution lines, no recorded output rewritten. Pass, also after the design.

## Project Structure

```text
src/gui/factory_run_page.cpp         costText, refresh
src/ai/factory/factory_run.cpp       the usage part of the record
tests/gui/test_factory_panel.cpp     runPageCostIsTheRunnersCost
```

## How to check

The test was written with the code and not run red before it. `test_factory_panel` and `core.factory_run` passed in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`.

`ctest --preset agent-ninja-release -R "^test_factory_panel$"`. Fault patches (not run): `4563-old-field.patch`, `4563-zero-for-unknown.patch` must turn `runPageCostIsTheRunnersCost` red.
