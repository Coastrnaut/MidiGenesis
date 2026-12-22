# Implementation Plan: Product-side scope checks (MG-1130)

**Branch**: `feat/g-scope-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`mg_evidence kit check` reads the scope track and the scope checks with their targets from `mg.kit.locks/1` and
computes N_base, N_scope and every verdict itself, on its own product tuples (the MG-1045 extraction). The closed kinds
are MG-1102 FR-008's `program`, `pitch_range`, `notes_per_bar`, `bar_count`, plus `key` (the product key estimate,
KK profile, notes only, count input, `tonic` and `mode` target). Files that still carry `N_base`, `N_scope` or a
`pass` are refused. MG-1102's product leg (ProductLeg.cmake) passes each case's scope verbatim and compares N_base,
N_scope, E_max and each verdict; G21 joins with the key label and pitch-class counts. The kit's S-1/S-2 fixtures and
the 0 USD controls writer state scope tracks and checks; every typed expected value stays.

## Technical Context

**Language/Version**: C++20; CMake script tests

**Primary Dependencies**: mg_core (`midi/smf`, `analysis/key_estimate`), mg_evidence_lib (Qt-free)

**Storage**: N/A (JSON files in and out)

**Testing**: `evidence.r8_kit_ver_check` (+ the other `r8_kit_ver_*` modes), `oracle.lock_contract` (with the product
leg), `evidence.r8_kit_ctl_*`, `governance.oracle_independence`

**Target Platform**: Windows x64 of record; Linux, macOS

**Project Type**: Qt-free command-line evidence tool

**Performance Goals**: N/A (dozens of small files)

**Constraints**: mg_evidence stays Qt-free; the oracle (tests/oracles/lock) is unchanged and links no product code;
exact integer arithmetic for notes per bar

**Scale/Scope**: one source file (check.cpp); 17 lock files, the G base and 17 output/fault hex listings with their 18
hash pins (research R5); three CMake test drivers (verify, controls, product leg); PROTOCOL.md

## Constitution Check

- **II Qt-free core**: mg_evidence is Qt-free (configure-time guard). PASS.
- **V Proportionate, honest verification**: the oracle stays independent (no oracle edit); agreement is shown by the
  existing product leg with more fields; typed values unchanged. PASS.
- **VI Honest claims**: PROTOCOL.md states no study claim cites S11-8 before this passes. PASS.

## Project Structure

```text
tools/evidence/kit/verify/check.cpp          # computes N_base, N_scope, verdicts; refuses the old inputs
tests/evidence/kit/verify/g/*/locks.json     # scope track + checks (S-2 rows)
tests/evidence/kit/verify/t/locks-*.json     # S-1 tables (no scope or scope track)
tests/evidence/kit/verify/g/base.hex, */output.hex, faults/*.hex, midi.sha256  # the base realizes N_base 40, N_scope 10
tests/evidence/kit/verify/invalid/expected.json  # if it names N_base/N_scope inputs
tests/evidence/kit/verify.cmake              # new check rows: refusals, per-kind pass/fail, key
tests/evidence/kit/controls.cmake            # writer copies the case scope verbatim
tests/oracles/lock/ProductLeg.cmake          # brief inputs only; compares N_base, N_scope, E_max, checks; G21
tests/oracles/lock/PROTOCOL.md               # Not compared list, S11-8 open item closed
```

## Complexity Tracking

None.
