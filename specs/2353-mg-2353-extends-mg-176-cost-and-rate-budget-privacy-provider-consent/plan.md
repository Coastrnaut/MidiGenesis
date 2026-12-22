# Implementation Plan: A capped request must state its output limit (MG-2353)

**Branch**: `feat/r7-g003-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`BudgetedProvider::preflight` (src/ai/keys/budget.cpp) bounds a request by its input upper estimate plus its
`max_tokens`. A request without a positive `max_tokens` has a worst-case output of 0, so a cost, output-token or
total-token cap admits it with an understated worst case. This part refuses such a request before sending
(`budget.max_tokens_missing`, failure kind invalid request), after the RP-179 missing-price check and before the cap
crossings: no approver, no cap hit, recorded as a not-sent attempt.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (`ai/budget`)
**Storage**: none (the in-memory attempt ledger of the budgeted provider)
**Testing**: CTest; core check `backlog.r8_080.ac01` (mg_core_tests program `mg2353_max_tokens_cap_check`)
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core Qt-free and network-free; scripted providers only; MG-176/MG-177 retry loop unchanged
**Scale/Scope**: one constant, one preflight branch, one check

## Constitution Check

- II Qt-free core, no network. PASS
- No unauthorized spending: a cap can no longer be bypassed by a missing output limit. PASS
- V Honest verification: a planted MG-176 admission must fail the same checks. PASS
- Goldens: none change (shipped adapters always set a positive limit; research R2). PASS

## Project Structure

```text
include/midigenesis/ai/budget.h        # kMaxTokensMissingCode
src/ai/keys/budget.cpp                 # preflight refusal
tests/core_standalone/mg2353_max_tokens_cap_check.cpp   # backlog.r8_080.ac01 (+ planted MG-176 admission)
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if dropped)
```

## Complexity Tracking

None.

## Results

- Built mg_core_tests and mg_qt_tests. Targeted run after `git merge main` (19/19 passed): backlog.r8_080.ac01,
  test_budget (all existing MG-176 cases unchanged; they send positive max_tokens), test_llm_client, governance checks.
- Planted fault caught: the MG-176 admission (1 send) fails the refusal checks. Analysis C1 folded: an input-token cap
  alone admits a request without an output limit.
- Goldens: none changed. AC-2 split: restart and reporting scope of the missing-price refusal.
