# Implementation Plan: Tokenizer bound report, E >= billed (compared as B_ue)

**Branch**: `round8/specs-w1153` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1153-mg-1153-tokenizer-bound-report-e-billed/spec.md`

## Summary

One new read-only `mg_evidence` command, `token-bound --check`, in one new source file
(`tools/evidence/token_bound.cpp`), registered in `builtinCommands()`. It reads three planted or ended-lane inputs (the
usage file, the dated price table, the ended-lanes list), refuses any input outside the pre-fixed column list, computes
B_ue per row in integer micro-USD with checked arithmetic, applies check (i) (every non-zero usage class, tier marker and
fee must be an allowed priced class) and the bound check (E >= B_ue), writes one canonical JSON report labelled "scale
reference, not tuning", and exits 0 (all rows pass), 1 (a row fails, named) or a refusal code (input refused, nothing
computed, no report written). Tests are CMake-script CTests on planted fixtures with a committed expected report.

Formats, codes and the report schema: [contracts/token-bound.md](contracts/token-bound.md). Entities and validation:
[data-model.md](data-model.md). Decisions: [research.md](research.md).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang and Apple Clang on the development platforms)

**Primary Dependencies**: the existing `mg_evidence` skeleton (`tools/evidence/cli.h` envelope, exit table, `Args`),
`files.h` (`fileSha256`, byte read/write), `canonjson.h` (canonical JSON writer and strict JSON parse for the price
table). No new library, no Qt, no network.

**Storage**: input files given on the command line; one output report file (`--out`). Nothing else is written.

**Testing**: CTest `evidence.r8_token_bound` (check outcomes: all-pass, one-row fail, tie, planted cache-write premium,
planted size-tier premium, planted fee, no-usage row, byte-equal rerun, golden report) and
`evidence.r8_token_bound_refusals` (extra outcome column, missing column, unended lane, overflow, negative and non-integer
count, empty file, missing `--check`, forbidden path), both driven by `tests/evidence/token_bound/*.cmake`; regression:
`evidence.r7_skeleton` (help lists the new command), `governance.r7_evidence_no_qt` (still no Qt or network).

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development CI)

**Project Type**: developer/evidence CLI tool command (`mg_evidence`)

**Performance Goals**: not a goal; planted fixtures are under 20 rows. A 100,000-row file must finish (linear scan, no
quadratic step).

**Constraints**: offline, read-only, deterministic (byte-equal report for equal inputs; no timestamps, no absolute
paths in the report); never reads outcome or Q fields; refuses paths naming the holdout, the frozen bin-root, the freeze
worktree or the reserve-build binaries; never writes a bound, price or setting; no provider call.

**Scale/Scope**: one command, one source file (~350 lines), two CTests, ~16 fixture files.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 in the existing CMake target; no platform-specific code (paths via `std::filesystem`). |
| II Offline, deterministic core | PASS | Not in mg_core; no network; byte-equal report (SC-003). |
| III Modular, safe integrations | PASS | No provider, model or download; `governance.r7_evidence_no_qt` stays green. |
| IV MIDI correctness | N/A | No MIDI. |
| V Test-first, evidence | PASS | Fixture CTests written with the command; each FR maps to a fixture (FR-007); refusal fixtures must fail without the code. |
| VI Honest claims | PASS | Report labelled "scale reference, not tuning"; fixtures are planted and say so; the real F0 row 9 receipt is a separate later step (spec Assumptions). |
| VII Provenance, privacy | PASS | Report names input sha256 values; no secrets, keys or outcome fields read or written. |
| Scope constraints (bounded resources, typed failures) | PASS | Checked integer arithmetic, typed refusal codes, no crash on malformed input. |

No violations; Complexity Tracking is empty.

Post-design re-check (after Phase 1): unchanged, PASS. The exit-1 choice for row failures (research.md D2) is a
documented reversible decision, not a constitution deviation.

## Project Structure

### Documentation (this feature)

```text
specs/1153-mg-1153-tokenizer-bound-report-e-billed/
├── spec.md
├── plan.md              # this file
├── research.md          # decisions D1-D10
├── data-model.md        # usage row, price table, ended-lanes list, report
├── quickstart.md        # fixture runs and expected exit codes
├── contracts/
│   └── token-bound.md   # command line, input formats, codes, report schema
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
tools/evidence/
├── token_bound.cpp      # NEW: tokenBoundCommand(); parse, check (i), B_ue, report
├── commands.cpp         # register tokenBoundCommand()
└── CMakeLists.txt       # add token_bound.cpp to the mg_evidence sources

tests/evidence/
├── CMakeLists.txt       # register evidence.r8_token_bound and evidence.r8_token_bound_refusals
└── token_bound/
    ├── check.cmake      # outcome cases + golden + byte-equal rerun
    ├── refusals.cmake   # refusal cases
    └── fixtures/        # planted usage files, prices.json, ended-lanes.tsv, expected report
```

**Structure Decision**: the command joins `mg_evidence` (the Qt-free evidence tool that already holds the other
receipt checks) as one file, following the MG-1140 `listening-check` pattern (single file, read-only, own error codes).

## Dependencies and divergence

- **MG-1134** fixes the per-request usage fields and E in the run records. That spec does not exist yet. This plan pins
  a provisional column list in the contract (D1). Before `/speckit-implement`, the implementer compares the contract's
  column list with MG-1134's specified fields; any difference is a spec/contract edit on this feature before its gate
  (no code depends on it until then). If MG-1134 is still unspecified when implementation starts, T001 records that and the parser is built
  on the provisional list; the comparison is then repeated before the gate (T016).
- **MG-1127** fixes W pricing and the dated price table. The price-table format here is this command's own input
  format (D3); a conversion from MG-1127's table, if its format differs, is a later step outside this feature.
- Neither predecessor's code is linked: the command only reads files, so pre-building on planted fixtures is safe.

## Complexity Tracking

None.
