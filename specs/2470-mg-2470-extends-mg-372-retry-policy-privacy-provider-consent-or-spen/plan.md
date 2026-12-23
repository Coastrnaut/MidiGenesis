# Implementation Plan: MG-2470 Take history for retried requests (extends MG-372)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2470-mg-2470-extends-mg-372-retry-policy-privacy-provider-consent-or-spen/spec.md`

## Summary

Add a Qt-free, read-only take-history read model for one role task, built only from what MG-340/341/372 already store
(attempt rows, journal entries with `retry_of`, `attempt.retry_decision` events, candidate and proposal rows), and a
`midigenesis_ws take-history` read verb in the workspace command line. The read model also checks the residual MG-372 promise: at
most one candidate per chain, attached to the succeeded take, with its proposal state, and no branch moved before
acceptance (checked by the test, not by the reader). No schema migration, no write, no provider call.

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang on Linux/macOS dev platforms)

**Primary Dependencies**: mg_core workspace module (`include/midigenesis/workspace/*`); the command line verb lives in
`mg_ws_cli` (Qt Core + Sql storage adapter, as every `ws` verb); no new dependency.

**Storage**: existing workspace store port (`WorkspaceStore`, `include/midigenesis/workspace/store.h`); read-only; no
migration.

**Testing**: CTest. Qt-free standalone check in `mg_core_tests` (memory store, scripted mock provider from
`tests/core_standalone/retry_policy_scenario.h`), plus one command-line test over a SQLite project.

**Target Platform**: Windows x64 of record; Linux and macOS dev CI.

**Project Type**: desktop application with Qt-free core library and command line.

**Performance Goals**: a 100-chain history of 10 takes each reads in under 1 s on the memory store.

**Constraints**: mg_core stays Qt-free and network-free; zero writes; no prompt, response, key, credential or path in
any output (FR-010); mocks only in tests.

**Scale/Scope**: at most 100 chains per task (clarification), at most `kMaxAttemptsLimit` (10) takes per chain.

## Constitution Check

- I Native toolchains: C++/CMake only; no new scripting. PASS
- II Local-first, deterministic core: read model in mg_core, no Qt, no network. PASS
- III Optional integrations: no provider touched; the CLI verb is read-only. PASS
- V Proportionate verification: one standalone check with planted faults plus one CLI test. PASS
- VI Honest quality: mock providers are labelled mocks (`isMock()`); nothing is claimed about real models. PASS
- VII Privacy: output carries ids, numbers, classes and fixed text only. PASS
- Studio 2.0 durable composition: no competing mutable score; nothing applied before acceptance is asserted. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2470-mg-2470-extends-mg-372-retry-policy-privacy-provider-consent-or-spen/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/take-history.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/take_history.h   # new: TakeRow, TakeChain, TakeHistory, readTakeHistory(), takeHistoryToJson()
src/workspace/take_history.cpp                 # new (globbed into mg_core by src/CMakeLists.txt)
src/cli_ws/ws_cli.cpp                          # + "take-history" in the command table and cmdTakeHistory (cmdHistory pattern)
tests/core_standalone/take_history_check.cpp   # new: memory-store check with planted faults
tests/workspace/CMakeLists.txt                 # + take_history_core_check program and tests
tests/core_standalone/take_history_scenario.h  # new: planted chains shared by both tests
tests/cli/CMakeLists.txt + tests/cli/ws_take_history_check.cpp  # new CLI test over a SQLite project
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new verb, new schema literal)
tests/governance/gate_core_step/core-step-dropped-tests.tsv           # row for the CLI test if the core filter drops it
```

**Structure Decision**: the read model sits next to `retry_policy.cpp` in the workspace module and follows the
journal's `retry_of` links itself in one read transaction (`RetryPolicy::chain` opens a transaction per attempt, which is
too slow for 1000 takes and could see two states); the test compares its numbers with `RetryPolicy::attemptNumber`. The CLI verb follows
`cmdHistory` (open read-only with `openReadOnly`, `WorkspaceService::open`, text or `--json`).

## Complexity Tracking

No violations.
