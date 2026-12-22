# Implementation Plan: Per-song reported tokens and dry-run bounds against mock usage (MG-1378)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-1. The factory runner writes each attempt's `usage` block as `{reported, input_tokens, output_tokens}`
(src/ai/factory/factory_run.cpp:773); an unreported usage is stored with zero counts, and `TokenUsage::reasoningTokens`
with `reasoningReported` (include/midigenesis/ai/provider.h:122-129) is dropped. The record gains an optional
`usage.reasoning_tokens`, written only when `reasoningReported` is true (an additive field of `mg.factory.attempt/1`; old
records read as not reported). A new Qt-free function `songTokenUsage(runDir)` in a new file
src/ai/factory/factory_song_usage.cpp reads every attempt record of every planned cell and builds the per-song rows; the
factory batch CLI (src/cli/factory_batch_cli.cpp, beside `cells` and `status`) gains the read-only `factory song-usage
--run DIR [--json]`.

AC-2. The aisong dry run (tests/tools/real_validation.cpp:7188-7256) prices the plan stage and the role calls with
`dryCellUsd` (decimal USD) from `estimateInputTokensUpperBound` + 400, `kDryTurnReturnTokens` growth and `max_tokens`. Each
dry-run cell gains an additive integer `bounds` block: per request number `input_tokens`, `output_tokens`,
`reservation_micros`, and stage totals; computed by one new integer helper `dryRequestBounds` that the decimal `worst_usd`
is checked against (the decimal fields keep their values). A new strict-row command `dry-compare` (like `gen-census`,
real_validation.cpp:9686) reads `<dry>/dry-run.json`, `<run>/result.json` and the run's wire log (`wire.jsonl`, result
events with role labels and usage, as read by `wireLogTotals`, real_validation.cpp:1351) and writes
`mg.real.dry_compare/1`. It refuses non-mock runs and mismatched identities and never copies the wire log's `charged`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core factory (`include/midigenesis/ai/factory.h`, `src/ai/factory/factory_run.cpp`, new
`src/ai/factory/factory_song_usage.cpp`), factory batch CLI (`src/cli/factory_batch_cli.cpp`), the paid-run driver
`mg_real_validation` / `mg_real_run` (`tests/tools/real_validation.cpp`, Qt) for AC-2
**Storage**: no new store; one optional record field (`usage.reasoning_tokens`), one additive dry-run block (`bounds`),
one new output file written only where `--out` names it (`dry-compare.json`)
**Testing**: Qt-free program `factory_song_usage_check` (tests/core_standalone/factory_song_usage_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.cap_0092.ac01_per_song_reported_tokens_tagged`; Qt test program
`test_real_validation_dry_compare` (tests/qt/test_real_validation_dry_compare.cpp, links `mg_real_validation`) registered
in tests/qt/CMakeLists.txt as `backlog.cap_0092.ac02_dry_bounds_vs_mock_usage`; existing `core.factory_run*`,
`test_real_validation_budget` and `test_real_validation_plan_limit` unchanged and still passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds (the Qt test runs where the Qt build runs)
**Project Type**: desktop app with a Qt-free core, CLI and MCP; paid-run driver under tests/tools
**Performance Goals**: one pass over a run folder's records; one pass over a wire log
**Constraints**: mg_core stays Qt-free and network-free; both new commands read only; zero outbound connections in tests
(planted run folders; the mock adapter with `--mock yes`; the existing dry-run send counters must stay 0); no charged,
spent or billed wording in either output; no prompt, answer, key or credential text
**Scale/Scope**: about 150 lines for the report, 10 in the record writer, 20 in the CLI; about 200 lines in
real_validation.cpp; two test programs

## Constitution Check

- I/II Qt-free, offline core: the report lives in mg_core (src/ai/factory); the comparison lives in the Qt paid-run
  driver, which already links Qt. PASS
- III Safe optional integrations: both commands are read-only; the dry run still sends nothing (its send counters are
  checked as today, `real.dry_run_send`); no resend, no provider or key switch. PASS
- V Proportionate verification: one Qt-free and one Qt test, planted inputs; existing factory and dry-run tests as
  regression. PASS
- VI Honest measurement: missing usage is never zero, reasoning is never assumed, mock money is 0 and labelled mock. PASS
- VII Privacy: integers, labels and hashes only. PASS

Post-design re-check: PASS (no new dependency, no format version bump, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1378-mg-1378-privacy-provider-spend-ledger-system-present/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/song-usage.md  contracts/dry-compare.md
└── checklists/requirements.md, checklists/<domain>.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          # SongTokenUsage row, songTokenUsage(runDir), songTokenUsageJson
src/ai/factory/factory_song_usage.cpp     # new: the per-song report
src/ai/factory/factory_run.cpp            # record usage gains optional reasoning_tokens (line ~773)
src/ai/CMakeLists.txt (or the file listing src/ai/factory sources)   # add factory_song_usage.cpp
src/cli/factory_batch_cli.cpp             # `factory song-usage --run DIR [--json]` (kBatch set, usage text)
tests/tools/real_validation.cpp           # dryRequestBounds, bounds block in the aisong dry run, cmdDryCompare,
                                          # strict row {"dry-compare", {"dry", "run", "out"}}
tests/core_standalone/factory_song_usage_check.cpp      # backlog.cap_0092.ac01_*
tests/qt/test_real_validation_dry_compare.cpp           # backlog.cap_0092.ac02_*
tests/privacy_provider.cmake, tests/qt/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the new rows
tests/resources/generated/reference/interfaces/interface-index.json   # regenerate if the index lists factory CLI rows
```

**Structure Decision**: extend the factory module and the paid-run driver in place; no new library.

**Shared with**: tests/privacy_provider.cmake (every spend-ledger sibling, append-only rows). MG-1376
(specs/1376-mg-1376-privacy-provider-spend-ledger-system-measure, read at b34239642b): src/cli/factory_batch_cli.cpp and
its `kBatch` set (MG-1376 adds `factory accepted-cost`, this plan `factory song-usage`; one row each, merge both), and the
attempt record format written by src/ai/factory/factory_run.cpp (MG-1376 reads `mg.factory.attempt/1` records and the
`spendSoFar` pricing rule there without editing the file; this plan adds the optional `usage.reasoning_tokens` field,
additive, which MG-1376's reader ignores). No function, command, schema or test name is shared: MG-1376 owns
`acceptedCosts`, `mg.factory.accepted_cost/1` and every cost figure; this plan owns `songTokenUsage`,
`mg.factory.song_usage/1` and token counts only. MG-1338 is expected to read MG-1376's report. tests/tools/real_validation.cpp
is shared with MG-1374 and MG-1375 (role limits and preflight estimate; this plan adds only `dryRequestBounds`, the
`bounds` block and `dry-compare`).

## Splits (proposed, new ids needed)

- GUI: show the per-song token rows in a studio factory panel (src/gui, studio window slot).
- Per-role dry-run bounds once role calls can carry their own output limits (MG-1374 AC-2): the comparison then reads a
  per-role bound instead of the shared one.

## Complexity Tracking

None.
