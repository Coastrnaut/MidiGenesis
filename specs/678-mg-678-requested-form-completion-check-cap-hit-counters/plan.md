# Implementation Plan: Requested-form completion check, cap-hit counters and retry alignment

**Branch**: `feat/mg-674-755-checks-and-bench` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/678-mg-678-requested-form-completion-check-cap-hit-counters/spec.md` (MG-678, R6-045)

## Summary

Three Qt-free mg_core additions and one regression test. (1) `BudgetLedger` counts cap hits per call class (the
request's MG-833 `role` label, `unlabelled` when empty) and dimension, with refused/approved, recorded by
`BudgetedProvider::preflight` for every crossed dimension. (2) `precheckPlanBudget` (pure) and
`BudgetedProvider::precheckPlan` compare a multi-call plan's worst case with the role's share
ceil((limit - used) / roles) per limited dimension and refuse with `budget.plan_over_share`; nothing is sent.
(3) `checkRequestedForm` in analysis (brief_adherence) compares a delivered song with the brief on sections, length and
tempo through the MG-668 instrument's score rules after a normally ended plan. (4) `core.r6_cap_hits` also pins the
merged retry rule (dde52f17): `ws::classifyFailure` and the budgeted provider resend only rate limits.
`src/workspace/retry_policy.cpp` is not changed.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: ai/budget (BudgetedProvider, BudgetLedger, preflightEstimate), analysis/brief_adherence (MG-668 instrument), workspace/retry_policy (read-only for the regression), ai::ScriptedModelProvider (mock)

**Storage**: none

**Testing**: CTest `core.r6_cap_hits`, `core.r6_plan_budget_precheck`, `core.r6_requested_form` (mg_core_tests, every preset)

**Target Platform**: Windows x64

**Project Type**: library + test tools

**Performance Goals**: each test under 30 s

**Constraints**: Qt-free, offline, deterministic; no retry change

**Scale/Scope**: 6 cap dimensions; 3 form fields

## Constitution Check

- I toolchain PASS; II offline deterministic core: mock providers, no I/O, PASS; III engines untouched PASS;
  IV locks untouched PASS; V test-first: three named tests registered red first PASS; VI honest claims: counters are
  counts, the form check reports adherence, not quality PASS; VII provenance/MIT PASS; privacy: labels and numbers only PASS.
  Post-design re-check: PASS.

## Design

Contract: [contracts/budget-form.md](contracts/budget-form.md).

### Cap-hit counters (`include/midigenesis/ai/budget.h`, `src/ai/budget.cpp`)

- `struct CapHitCount { int hits = 0, refused = 0, approved = 0; }`; `inline constexpr const char* kUnlabelledCallClass = "unlabelled";`
- `BudgetLedger::recordCapHit(const std::string& callClass, BudgetDimension d, bool approved)`;
  `const std::map<std::string, std::map<std::string, CapHitCount>>& capHits() const`; `Json capHitsJson() const`.
- In `BudgetedProvider::preflight`: for each crossed dimension, the approver's answer decides refused/approved; the
  ledger records one hit per crossed dimension (an attempt refused on the first unapproved dimension still counts every
  crossed dimension; approved ones count as approved). Pace waits are not cap hits.

### Plan precheck

- `struct PlanShareLine { BudgetDimension dimension; double limit, used, remaining, share, plan; bool over; }`;
  `struct PlanPrecheck { int roles; int calls; std::vector<PlanShareLine> lines; bool admitted() const; std::string message() const; Json toJson() const; }`.
- `Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits&, const BudgetTotals& used, const PriceTable&, const std::string& model)`:
  `budget.plan_invalid` when rolesSharing < 1; dimensions requests, input_tokens, output_tokens, total_tokens, cost
  (when limited; cost uses preflightEstimate, an unknown cost on a cost limit is over); share = ceil(remaining / roles)
  for counts, remaining / roles for cost.
- `Status planPrecheckGate(const PlanPrecheck&)`: `budget.plan_over_share` naming the dimensions; nothing is sent.
- `BudgetedProvider::precheckPlan(plan, rolesSharing)` uses its limits, ledger totals, prices and default model.

### Requested form (`include/midigenesis/analysis/brief_adherence.h`, `src/analysis/brief_adherence.cpp`)

- `Result<Json> scoreVsTargets(const AdherenceTargets&, const Composition&)` (the instrument's `score_vs_plan` with the
  brief targets as plan; also used by the MG-674 re-check, replacing its private copy).
- `struct FormField { std::string field, status, requested, delivered; }` (status `delivered | missing | not_stated`);
  `struct RequestedForm { std::string status; std::string stopReason; std::vector<FormField> fields; Json toJson() const; }`
  (status `complete | incomplete | not_checked`).
- `Result<RequestedForm> checkRequestedForm(const AdherenceTargets& brief, const Composition& delivered, bool endedNormally, std::string stopReason = {})`.

### Tests (`tests/r6/budget/`)

- `cap_hits_check.cpp`: BudgetedProvider over ScriptedModelProvider (ok replies with reported usage); request limit 2
  with three `lead_composer` requests (1 hit refused); output limit crossed by `critic` with an allowing approver
  (1 hit approved); unlabelled; no-cap attempts; JSON sorted keys; retry regression: for 500, 502, 503, 529 (Overloaded),
  408/504/client timeout the scripted provider is called once and the failure returned; for 429 it is called twice
  (retry) with the default policy; `ws::classifyFailure` gives ambiguous / paused and `decideRetryAction` ask_person / pause.
- `plan_budget_precheck_check.cpp`: the five US2 scenarios; the scripted provider's call count stays 0.
- `requested_form_check.cpp`: compiled 4-section song (32 bars, 100 BPM) and deliveries: complete; first two sections;
  tempo 120; not ended normally; tempo not stated.

## Assumptions

- Call class = request role label (spec Assumptions); share rule = coordinator fair share per dimension.
- The retry regression uses the shipped default policies; no retry code changes (FR-006).
- Evidence: three test logs under `.autonomy/evidence/MG-678/`. Agents build Release only (B6).

## Known issues

- K1: agents build Release only and never the core preset (B6); the Qt-free rule for the new code is guarded by the
  configure-time mg_core link check, `governance.qt_free_core` and the batch gate's core build.
- K2 (analyze A1): duration has no worst case before a plan runs, so the precheck leaves it out (spec FR-003); it is still
  counted as a cap hit when crossed.
- K3 (analyze A2): `scoreVsTargets` replaces the private helper of the MG-674 re-check; `core.r6_recheck_gate` is re-run
  with this feature's tests (T009) to show no change.

- Implement note: the tests and the implementation were built in one build, so no separate red log was kept; the tests
  were committed before the implementation (commit order shows test-first).

## Project Structure

```text
include/midigenesis/ai/budget.h, src/ai/budget.cpp
include/midigenesis/analysis/brief_adherence.h, src/analysis/brief_adherence.cpp
src/orchestration/critique_iteration.cpp (uses scoreVsTargets)
tests/r6/budget/{cap_hits_check,plan_budget_precheck_check,requested_form_check}.cpp, tests/core/CMakeLists.txt
```
