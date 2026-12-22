# Implementation Plan: Same-cell retry on an authorized key after a confirmed credit rejection (MG-1321)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The key ring (include/midigenesis/ai/key_ring.h, src/ai/keys/key_ring.cpp) already classifies failures
(`classOf`, key_ring.cpp:470: SpendLimit → CreditRefusal; Overloaded, ServerError, Timeout, Cancelled, Network,
MalformedResponse → Uncertain), releases a credit refusal with an error status instead of charging it
(`keyRingCostWithoutUsage`, :502-505), and on a SpendLimit failure calls `KeyRingSession::creditExhausted`
(:726), which marks the key and makes the next usable key active with an announced, recorded rollover. The decorator
`KeyRolloverProvider::send` (:753-784) makes exactly one inner call and never resends.

This feature adds, Qt-free in mg_core:
1. Two optional ledger arrays in `mg.keyring_ledger/1`, written only when not empty so older ledgers keep their bytes:
   `retry_authorizations` (person-recorded key labels) and `cell_attempts` (one entry per attempt).
2. A pure decision `decideCellRetry` (confirmed credit rejection? authorized? eligible? within the bound? uncertain
   attempt pending?) and an opt-in runner `CellRetryRunner::send(cellId, request)` around the existing
   `KeyRolloverProvider`, which records each attempt and resends the byte-identical request only when the decision says so.
3. Person-only studio CLI rows in src/cli/studio/studio_keys.cpp: `keys retry-authorize`, `keys retry-revoke` (both with
   `--i-authorize`) and `keys resolve-attempt` (records `answered` or `not_billed` for an uncertain attempt);
   `keys list` shows authorizations and attempts.
No send path changes for callers that do not pass a cell id (old route). Paid lanes adopting the runner and authorizing
keys is operator work.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core ai (key_ring.h, provider.h, budget.h), core hash (`sha256Hex`, include/midigenesis/core/project.h
via hash.h:7); studio CLI src/cli/studio/studio_keys.cpp
**Storage**: the key-ring ledger file (mg.keyring_ledger/1, atomic save `saveKeyRingLedger`); two optional arrays, capped
at kMaxRolloverRecords (10,000) attempts like the rollover log
**Testing**: new program `cell_retry_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake:
`backlog.cap_0035.ac01_confirmed_credit_rejection_same_cell` (mock confirmed rejection, authorized eligible key, identical
hash, bound, separate entries, old route), `backlog.cap_0035.ac02_authorized_eligible_key_only` (unauthorized, no terms,
cap too small, not_permitted), `backlog.cap_0035.ac03_replay_after_ambiguous_disconnect` (planted disconnect, timeout,
overload, rate limit; replay refused until resolved); CLI test `cli.cap_0035_keys_retry` in tests/cli/studio/keys/keys.cmake
(its own area file). Regression: `core.r6_multikey_*` (rollover, caps, no_resend, hard_stop, failure_costs, terms),
`governance.r6_multikey_redaction`, `cli.r6_studio_keys*` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none beyond the existing ledger save per attempt
**Constraints**: mock providers only (`isMock()`), planted ledgers in test temp folders, zero outbound connections; no key
text, prompt or response stored; no resend outside the decision; rate limits never switch keys
**Scale/Scope**: about 250 lines in a new src/ai/keys/cell_retry.cpp, ledger fields in key_ring.cpp, three CLI rows,
one test program, one CLI test

## Constitution Check

- I/II Qt-free, offline core: decision, runner and ledger fields in mg_core; tests use mocks. PASS
- III Safe optional integrations: no silent switch (every rollover and retry announced), no automatic resend of
  uncertain requests (FR-006), a retry only after the provider confirmed nothing was processed. PASS
- V Proportionate verification: one focused program with planted cases, one CLI test, multikey tests as regression. PASS
- VII Privacy: labels, hashes, codes and times only. PASS
- Studio 2.0 human control: authorization and resolution are person-only CLI actions with an explicit flag. PASS
- Owner rules: per-lane keys and "spend refusal reruns the same cell" are honoured; "a 429 never switches keys" kept. PASS

Post-design re-check: PASS (no new dependency; old ledgers keep bytes; no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1321-mg-1321-privacy-provider-evaluation-harmony-operator-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/cell-retry.md
└── checklists/requirements.md, checklists/credit-retry.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h        # RetryAuthorization, CellAttempt in KeyRingLedger; session methods
include/midigenesis/ai/cell_retry.h      # requestContentHash, decideCellRetry, CellRetryRunner
src/ai/keys/key_ring.cpp                 # ledger JSON (optional arrays), session authorize/revoke/resolve/recordAttempt
src/ai/keys/cell_retry.cpp               # decision and runner
src/cli/studio/studio_keys.cpp           # keys retry-authorize, keys retry-revoke, keys resolve-attempt; keys list fields
tests/core_standalone/cell_retry_check.cpp       # backlog.cap_0035.ac01..ac03
tests/cli/studio/keys/keys.cmake, keys_cli_check.cpp   # cli.cap_0035_keys_retry (new mode)
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for the new CLI rows
```

Shared with: tests/privacy_provider.cmake (sibling privacy/provider features MG-1320, MG-1349 and others add their own
blocks); src/ai/keys/key_ring.cpp and src/cli/studio/studio_keys.cpp are also MG-871/872/3528 files: new fields follow the
MG-3528 "written only when set" pattern.

**Structure Decision**: an opt-in runner beside the decorator (clarification 1); the decorator's one-call rule and its
tests stay as they are.

## Splits

- GUI split (studio window slot, new id needed): the keys panel (src/gui/keys_panel.cpp) shows retry authorizations and
  cell attempts and offers the person actions.
- Adoption split (operator/lead): wiring the factory or lane drivers to pass cell ids to the runner is a separate id;
  this feature delivers the runner and its tests only.

## Operator part (never an agent)

Authorizing real keys, running paid lanes, and resolving real uncertain attempts.

## Complexity Tracking

None.
