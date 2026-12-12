# Implementation Plan: real_validation CLI dry run (MG-1216)

**Branch**: `feat/mg-1215-1219-rv-cli` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

The fullsong and aisong dry-run branches gain a CLI path when `g_cli` is set: a helper `cliDryPlan(...)` builds the
`cli_plan` block (group A's `buildCliArgs` for the single-turn argv with a placeholder system prompt; the group B runner's
argument order plus the MG-1215 isolation extras for the loop template; the bridge program file name and arguments),
each cell gains the bound fields and the tool lists, and `finishDryRun`/`dryCaps` treat provider `claude-cli` as
"nothing booked" (no share reason) and print `run worst_estimate_usd`. Nothing here builds a chain or starts a process.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: group A `ai::buildCliArgs`, `orch::roleToolSets`, MG-374
critique tools | **Storage**: `<out>/dry-run.json` | **Testing**: tests/qt/test_real_validation_cli.cpp |
**Constraints**: zero processes, zero chain builds; API dry plans unchanged | **Scale/Scope**: ~150 lines

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | Pass: no core change |
| III Safe integrations | Pass: nothing started; estimates labelled, never booked |
| VI Honest quality | Pass: estimate basis stated |
| VII Privacy | Pass: no prompt text; program file name only |

## Project Structure

```text
tests/tools/real_validation.cpp        # cliDryPlan, dry-run branches, finishDryRun/dryCaps
tests/qt/test_real_validation_cli.cpp  # dry-run tests (fake record file absent, fields present)
```
