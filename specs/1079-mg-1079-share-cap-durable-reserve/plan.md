# Implementation Plan: Share cap, durable reserve, no resend, deadlines, truncation

**Branch**: `round8/mg-1078-1101-paidroute` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1079-mg-1079-share-cap-durable-reserve/spec.md`

## Summary

Slice A (US1-US4, US6) then slice B (US5):

1. **Micro-USD everywhere in the tool**: `parseUsdMicros` (MG-1078, `src/ai/authorization.cpp`) parses `--cap` and
   `--allowance-usd`; `ShareConfig` holds `capMicros`, `allowanceMicros` (optional), `shareCapMicros`; `spendTotal` and
   the wire guard's check compare integer micro-USD (the dispatch line keeps `worst_usd` as written today).
2. **Durable reservation** stays the dispatch line written under `SpendLock` before the send (share spend file) plus the
   key ring's `preflight` reservation (`KeyRingSession`), both before transport; the wire guard adds the allowance check
   (run's own reserved + spent, counted from this run's dispatch/result ids) and the cumulative-cap check
   `budget.cap_below_spent`. New codes `budget.over_allowance`, `budget.over_share`, `budget.over_combined` map the
   existing refusals of the wire guard and key ring (the key ring's own `keyring.*` codes stay for key-level refusals).
3. **Uncertain**: existing checkpoint (`uncertain_not_resent`) and key-ring `keepReserved` paths; new tests with a
   recorded transport that times out after dispatch, and a crash between reservation and send for both the share spend
   file and `ws::ProviderBudget` (MG-485) recovery.
4. **Deadlines** (`src/ai/budget.cpp`): `checkDeadline(nowMillis, requestTimeoutMs, campaignEndMillis)` ->
   `budget.deadline_after_end` / `budget.campaign_ended`; the wire guard calls it before each send; the campaign end is
   the profile's `end_utc` or `kKeyRingHardStopUtc` (unchanged hard stop when no profile).
5. **Truncation**: the production stage check (`AB` and every provider stage) refuses a reply whose stop reason is
   `max_tokens`/context exceeded, or whose failure is `response.truncated`, with `ab.truncated`/`stage.truncated`
   before parsing; the charge is already recorded by the wire guard. `stageTable` takes the album-bible limit from the
   profile (default 4096).
6. **Budget profile** (slice B, Qt-free, `include/midigenesis/ai/budget_profile.h`, `src/ai/budget_profile.cpp`):
   strict parse of `mg.budget_profile/1` ([contracts/budget-profile.md](contracts/budget-profile.md)); the tool's
   `--budget-profile FILE` replaces the compiled constants (combined cap, share caps, end, opening seed, key labels,
   ledger name, album limit) in `resolveShare` and the key-ring session; owner-only shares need an opening entry
   (`mg.share_opening/1`) in the profile ledger; dispatch lines get the optional `budget_profile_sha256` field
   (`kWireDispatchOptionalFields`, listed in `docs/guides/privacy-security.md` for `docs.audit_fields`).
7. **Workspace budget** (`src/workspace/provider_budget.cpp`): no behaviour change expected; add the concurrency and
   crash-recovery tests; `provider_pause.cpp`/`provider_audit.cpp` change only if a test shows a resend or a missing
   audit line for an uncertain attempt.

## Technical Context

**Language/Version**: C++20 (MSVC of record)

**Primary Dependencies**: mg_core (`Json::parseStrict`, `Result`), MG-1078 validator helpers; Qt Core in the tool

**Storage**: share spend files, key-ring ledger, profile ledger (`<ledger dir>/<ledger_name>`), workspace SQLite (tests)

**Testing**: core program `budget_limits_check` (CTest `core.budget_deadline`, `core.budget_profile_parse`,
`core.provider_budget_concurrency`, `core.provider_budget_crash`); Qt mock program `test_real_validation_budget`
(cases 1-17 of spec FR-013); regression `test_real_song_production`, the key-ring tests (`core.key_ring*`),
`docs.audit_fields`

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + developer tool

**Performance Goals**: reservation check < 5 ms per request on a 10,000-line spend file

**Constraints**: byte-identical outputs without a profile or allowance; no key, credential or network in tests; frozen
ledgers never touched (tests use temporary ledgers via `--key-ring-ledger` with `--mock yes`)

**Scale/Scope**: about 9-10 h (slice A ~5 h, slice B ~5 h)

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| II Offline core | profile and deadline code Qt-free; no network | PASS |
| III Safe integrations | reservation before send, no resend, owner-only caps cannot be raised by a file | PASS |
| V Test-first | 17 mock cases plus 4 core cases, negative cases for every refusal | PASS |
| VI Honest claims | truncated outputs never accepted; mock results labelled | PASS |
| VII Privacy | profile and ledgers hold labels and amounts only; owner quote stays in the ledger, not wire logs | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/budget.h, src/ai/budget.cpp          (deadline check)
include/midigenesis/ai/budget_profile.h, src/ai/budget_profile.cpp (new)
src/ai/key_ring.cpp                                          (profile values instead of constants when given)
src/workspace/provider_budget.cpp, provider_pause.cpp, provider_audit.cpp (tests; changes only on failure)
tests/tools/real_validation.{h,cpp}                          (micro-USD, allowance, deadlines, truncation, profile)
tests/core_standalone/budget_limits_check.cpp                (new)
tests/qt/test_real_validation_budget.cpp                     (new)
docs/guides/privacy-security.md                              (optional dispatch field)
```

**Structure Decision**: limits logic Qt-free in `src/ai` so the kit (MG-1043/1044) and the studio can reuse it.

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|------|-----|------------------------------|
| Slice B in the same id | fold register assigns the profile to MG-1079 | a separate id needs an amendment window; the lead may still split it (rule 7) |
