# Implementation Plan: Token-bound summary over every recorded billed call (MG-3515)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All in tools/evidence/token_bound.cpp (the `mg_evidence` tool, no Qt, no network):

1. `tokenBoundCommand()` (~412): `valueOptions` gains "summary-out" and "expect-calls"; `usage` appends
   " [--expect-calls N] [--summary-out SUMMARY.json]" AFTER "[--json]", so the existing usage-line match in
   tests/evidence/token_bound/check.cmake:100 still holds.
2. `runCheck` (~200): when "summary-out" is given, add it to `paths` before the forbidden-path loop (~208) so the same
   "holdout / bin-root / freeze / reserve-build" refusal applies. Parse "expect-calls" as a decimal integer >= 1 (else
   exit 2 evidence.usage.argument).
3. After the rows are read (~313, after the no_rows refusal) and before any file is written: if expect-calls differs from
   `rows.size()`, `refuse("token_bound.call_count", "expected N calls, the usage file has M; nothing was written")` (exit 7).
4. In the report loop (~340-370) also collect `overBound` (rows with `boundFail`) and `noUsageIds` (excluded rows, file order).
5. Right after the report file is written (~392) and before the none_compared / row_fail / class_unpriced throws, when
   summary-out is set, write the canonical summary (schema "mg.token_bound.summary/1", label kLabel, report_sha256 of the
   report text, calls, compared, over_bound, share_over_bound_ppm = over_bound * 1000000 / compared (0 when compared is 0),
   min_margin {margin_micro_usd, request_id} or null, no_usage {count, request_ids}). The `--json` envelope adds
   "summary_sha256" only when the summary was written.

Without the two options nothing changes: same code paths, the report text and the envelope are byte-identical
(expected-pass.json stays valid).

Tests: new script tests/evidence/token_bound/summary.cmake with fixtures `summary-6.tsv` (6 calls: 3 pass, 1 negative margin,
2 all "-") reusing fixtures/prices.json and ended-lanes.tsv (adding a lane row only if needed), and a hand-written
`expected-summary-6.json`. Registered in tests/evidence/CMakeLists.txt after the MG-1153 loop (~517) as
`backlog.mg_3515.ac01_summary_over_recorded_calls` and `backlog.mg_3515.ac02_no_usage_calls_named` (same script, a CASE
variable), label evidence.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_evidence's Args/Outcome/EvidenceError (tools/evidence/cli.h), mg::Json canonical dump, mg::sha256Hex

**Storage**: input TSV/JSON files; output report and summary JSON

**Testing**: `^backlog\.mg_3515\.`; rerun `^evidence\.r8_token_bound`

**Target Platform**: Windows x64 record; Linux and macOS

**Project Type**: CLI tool (mg_evidence)

**Performance Goals**: linear in rows

**Constraints**: offline, read-only except --out and --summary-out; MG-1153 output unchanged; integers only

**Scale/Scope**: one source file, one test script, two fixtures

## Constitution Check

- Offline, nothing sent, no provider call. PASS.
- Stored evidence replays unchanged: default output byte-identical (old route when the new options are absent). PASS.
- Tooling in C++/CMake; no Python. PASS.

Re-check after design: PASS.

## Project Structure

```text
tools/evidence/token_bound.cpp
tests/evidence/token_bound/summary.cmake
tests/evidence/token_bound/fixtures/summary-6.tsv
tests/evidence/token_bound/fixtures/expected-summary-6.json
tests/evidence/CMakeLists.txt
```

## Complexity Tracking

None.
