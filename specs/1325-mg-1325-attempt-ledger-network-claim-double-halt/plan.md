# Implementation Plan: Attempt ledger network claim and double-halt rule

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1325-mg-1325-attempt-ledger-network-claim-double-halt/spec.md`

## Summary

`mg_evidence attempt-ledger append` gains `--network none` and `--egress-capture FILE`. The event gains optional
`network` (`observed_none` | `declared_none`) and `capture_sha256`, written after `utc` only when the claim is made, so
old lines stay byte-identical. The capture (`mg.evidence.egress_capture/1`: whole-number `transport_attempts`,
`network_objects`, `host_lookups`) is read, checked and hashed; any counter above 0 refuses
(`evidence.attempt_ledger.egress_observed`), a malformed one refuses (`evidence.attempt_ledger.capture`). The reader
refuses other network values (damaged). `checkAppend` refuses attempt >= 3 of a cell whose attempts 1 and 2 each have a
`spend_refusal` (`evidence.attempt_ledger.double_halt`); `list` reports `double_halts` and `double halt: <cell>` lines.
Two cmake-script tests on planted ledgers register the backlog test names.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free)

**Primary Dependencies**: mg_core Json; tools/evidence files/canonjson/run helpers

**Storage**: `<run dir>/attempts-ledger.jsonl` (append-only)

**Testing**: `backlog.cap_0039.ac01_back_no_network_claim_egress_capture`, `backlog.cap_0039.ac02_rerun_provider_halt_same_cell`
(cmake -P scripts over mg_evidence); existing `backlog.cap_0488.ac01_append_attempt_attempt_ledger`, lane-switch tests

**Target Platform**: Windows x64 record; Linux/macOS development

**Project Type**: CLI tooling

**Performance Goals**: n/a

**Constraints**: append-only; old lines byte-identical; no network

**Scale/Scope**: 2 source files, 2 test scripts, CMake rows, interface index

## Constitution Check

I PASS (C++ tool). II PASS (Qt-free). III PASS (no network; records claims honestly). V PASS (planted files).
Post-design: PASS.

## Project Structure

```text
tools/evidence/attempt_ledger.h, attempt_ledger.cpp
tests/evidence/g005/network_claim.cmake, double_halt.cmake
tests/evidence/CMakeLists.txt
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
```

**Structure Decision**: extend the existing attempt ledger; the lane switch inherits the rule via `checkAppend`.

## Complexity Tracking

None.
