# Implementation Plan: The formatter has its own proof beside the grammar fuzzer (MG-2952)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The formatter suite of MG-734 exists beside the fuzzer of MG-726; this plan names the lines that prove it.

## Technical Context

C++ tests over the Qt-free core, offline, deterministic. No new file, option, stored data or contract, so there is no
research.md, data-model.md or contracts folder. No risk area (money, keys, consent, privacy, lost work).

## Constitution Check

V (honest verification): only tests that ran are named. All other principles: untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 | separate registrations | `tests/core/CMakeLists.txt`, blocks "MG-726" and "MG-734" |
| FR-002 | `core.r6_mgl_roundtrip_properties` | `tests/r6/mgl/roundtrip/properties_check.cpp` (P1 format twice, P2 plan survives, 5,000 generated plans, recorded faults) |
| FR-003 | `core.r6_mgl_roundtrip_shrink` | `tests/r6/mgl/roundtrip/shrink_check.cpp` (`droppedRegister`) |
| FR-004 | `core.r6_mgl_grammar_fuzz`, `_planted`, `_coverage` | `tests/r6/mgl/fuzz/` |

Commits: ffd0d7b582 and 69b18b9750 (fuzzer), e534b81066 (formatter suite), bfca494859 (added assertions).

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): all five
passed, tests 408, 409, 410, 417 and 418.

## Project Structure

`specs/2952-mg-2952-additions-mg-726-pcps/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
