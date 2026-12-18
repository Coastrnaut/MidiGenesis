# Implementation Plan: Song factory parity proof against the 400 (MG-3666)

**Branch**: `feat/mg-3649-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free `factory parity` module re-judges each song of a delivered catalogue through the MG-3657 post-step
(`postReply` into a scratch song folder under the run folder, rule set judge-400, no model call) and compares the
outcome with the harness status table; the CLI `midigenesis factory parity` writes `mg.factory.parity/1`. A CTest
drives the MG-3656 batch runner over 200 cells with the fake claude and compares its record with a committed expected
record. Implementation starts when MG-3656 is on proto/1217.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core (orchestration/factory_post.h, analysis/factory_judge.h, mgl chart and midi export,
MG-3659 record API); MG-3656 batch runner and MG-1205 fake claude for the run half
**Storage**: report JSON in a run folder; scratch song folders under it
**Testing**: CTest: `core.factory_parity` (synthetic catalogue, planted rows), `cli.factory_parity_fake200` (200 cells,
fake claude, 12 jobs, expected record)
**Target Platform**: Windows x64 (runs of record), Linux and macOS dev
**Performance Goals**: the 400 re-judged in under 10 minutes on the dev machine (no model call); 200 fake cells under
5 minutes
**Constraints**: no network, no real call, no writes into catalogue folders or MidiGenesis-out (decision 208), no
private content committed
**Scale/Scope**: 400 songs, 2 profiles; 200 cells

## Constitution Check

- I Platforms: Windows primary, Linux/macOS seams unchanged. PASS
- II Qt-free core: module in mg_core, CLI only parses. PASS
- III Offline default: no provider contact; refuses API-key variables and a non-fake claude. PASS
- IV C++ tooling: no Python added. PASS
- V Evidence and privacy: private catalogues read at run time only; report holds numbers, rule codes and hashes. PASS
- VI Spec Kit: full workflow, checklists reviewed. PASS
- VII Tests: synthetic fixtures with planted rows for every outcome kind. PASS

## Project Structure

```text
include/midigenesis/orchestration/factory_parity.h   ParityOptions, parity(), statusRows()
src/orchestration/factory_parity.cpp                   re-judge, compare, totals, report
src/cli/factory_post_cli.cpp                           `factory parity` subcommand (beside post/deliver/state)
tests/fixtures/factory/parity/                         synthetic catalogue (dev-fixture charts), status.tsv, overrides,
                                                       harness-reason map, fake200 expected record and plan
tests/core_standalone/factory_parity_check.cpp         core.factory_parity
tests/cli/factory_parity_fake200.cmake                 cli.factory_parity_fake200 (MG-3656 runner, fake claude)
docs/cli/README.md                                     command and report
```

**Structure Decision**: extend the MG-3657 orchestration module set; the run half reuses MG-3656 unchanged.
