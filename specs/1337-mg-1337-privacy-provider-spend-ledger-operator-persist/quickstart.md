# Quickstart: Per-request cost records (MG-1337)

Agent checks only: mock providers and planted records, zero outbound connections, 0 USD. Paid runs on real keys and the
comparison with the provider's usage page are operator-run and never done by an agent.

## Build and run the checks (slot root, through the build and test tokens)

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target spend_record_check mg_core_tests real_validation
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0051\.ac0[1-8]_.*|core\.r6_multikey.*|core\.budget_estimate_vs_recorded|core\.budget.*)$"
```

Expected: the eight `backlog.cap_0051` rows print `spend_record_check <case>: OK`; the regression rows keep passing
(see research R4 for the one stricter booking that may change an old expectation).

## What each case proves

| Case | Planted input | Expected |
|------|---------------|----------|
| ac01 | three tasks with 1, 2 and 4 mock calls, one refused | all three tasks in `spendByTask`; the planted summariser that drops failed tasks is caught |
| ac02 | two-key ring ledger, a rollover, an unresolved request on key 2 | `reconcileKeyRecords` matches; the planted second-key undercount is named with its amount |
| ac03 | usage on and one token past a micro-USD boundary; 0 and absent cache-write counts | amounts equal the test's own fixed-point key; float rounding and absent-as-0 are caught |
| ac04 | one cache write and one cache read, same base price | billed, booked, uncached-equivalent and write count separate; read-for-write substitution caught |
| ac05 | identical roles, limits, a truncated answer, known and unknown usage, through ring and budget | both bookings equal the independent formula; a shared wrong estimator is caught |
| ac06 | a fresh and a cached request, same tariff | equal uncached-equivalent; a discount-dependent reference is caught |
| ac07 | fixed usage over 3 and 4 attempted tasks | per-task figure is total/3 and total/4, denominator printed |
| ac08 | replayed records with missing, reported and estimated fields | only endpoint values labelled `reported`; a planted estimate labelled reported is caught |

## Operator use (not an agent step)

`real_validation ... --out <run folder> --spend-records <run folder>/spend-records.jsonl` during a paid run, then read
`<run folder>/spend-records.jsonl.summary.json` (per task and per key). Reservation before send, no resend and no silent provider or key switch are
unchanged.
