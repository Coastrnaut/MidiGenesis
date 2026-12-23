# Research: MG-1335

## R1 What is already on main
- Preflight build checks: tools/evidence/run_preflight.cpp with tools/evidence/runner_checks.cpp (`wrong_build` from the
  version and folder checks, `dirty_tree`), tested by `evidence.run_preflight_selftest` (run_preflight.cmake cases
  `version_mismatch`, `not_frozen_folder`, `dirty_tree`, which call `mg_evidence run-preflight`).
- Factory stop: src/ai/factory/factory_run.cpp `spendLike` (SpendLimit, Authentication, usage/credit/spend/login words)
  → `factory.spend_refusal`, exit 5; tested by `core.factory_run` (tests/core_standalone/factory_run_check.cpp:417, "no
  send after the spend refusal") and `cli.factory_cli_route` (usage-limit reply, cell 3 never started).
- HTTP 400 classification: tests/qt/test_resilience_http.cpp:98 ("spend 400" → `FailureKind::SpendLimit`, not retryable,
  one request).
- `mg_real_run` (tests/tools/real_validation.cpp:1313) halts every further send after any failure; never run by a test.
- Decision: name these; add only the two joining tests. Rationale: the ledger's planted failures are exactly the joins
  no test covers.

## R2 Counting entry starts (AC-1)
- Decision: the stand-in appends `<argv joined by spaces>\n` to `calls.txt` beside itself for every start except
  `--version --json`; the cases assert the file is absent or empty after a refusal and non-empty after the control run.
- Rationale: the version probe is part of the preflight; any other start is the run doing work. A count is evidence, an
  absent folder is an inference.
- Alternative: assert no entry folder (kept as a second assertion, not the only one).

## R3 Which driver for AC-2
- Decision: the factory runner with a test-only HTTP mock route.
- Rationale: it is the in-repository driver that sends rows and takes a route seam; the real provider class is exercised
  end to end against loopback.
- Alternatives: `mg_real_run` with a configurable endpoint (rejected: a test endpoint on the paid client weakens the host
  allowlist, and MG-1081 keeps it out of tests); a planted failure only (rejected: already covered by `core.factory_run`).

## R4 Threads and the mock server
- Decision: `jobs = 1`; if `runFactory` sends from a worker thread, the `MockHttpServer` lives in its own `QThread` with
  its own event loop so the provider's blocking send can be answered; the sender is built on the worker thread
  (`makeSender` per worker, factory.h).
- Rationale: providers are not shared between threads (factory.h comment); the server must not depend on the caller's
  event loop.

## R5 Zero tokens and booking
- Decision: assert the refused record has zero reported input and output tokens and `state` `refused`; booking rules are
  not asserted beyond "unchanged" (MG-1336 reconciles booked amounts).
