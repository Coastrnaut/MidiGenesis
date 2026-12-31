# Implementation Plan: Step allowance and wait bound in the plan precheck, section order in the form check, scope statement and truncation counts (MG-2648)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All changes extend MG-678 code in the Qt-free core:

1. Plan precheck (src/ai/keys/budget.cpp `precheckPlanBudget`, ~:298-340): a new `PlanBounds` argument (optional step
   allowance, optional wait bound) on a new overload; the MG-678 six-argument function calls it with empty bounds, so
   its result and `toJson()` stay byte-identical (old route). New `PlanStepLine` and `PlanWaitLine` beside the share
   `lines`; `admitted()`, `message()` and `planPrecheckGate` consider all three; new codes `budget.plan_over_steps`
   and `budget.plan_wait_over_bound`. Pace wait = (calls - 1) x ceil(60000 / requestsPerMinute).
2. Late cancellation: `BudgetedProvider::recordResult` (budget.cpp:476) sets `AttemptRecord::lateCancel` when the
   attempt was sent (`failedBeforeSending` false, :340-360) and the response failed with `FailureKind::Cancelled`;
   `BudgetLedger::record` (:180) counts `BudgetTotals::lateCancelledAttempts`; the precheck reports it. Charges are
   unchanged (the worst-case branch already charges such attempts).
3. Truncation counters: `BudgetLedger::recordStop(callClass, StopReason)` called from `recordResult` for sent attempts
   (call class = `req.role` or `unlabelled`, the rule at :445); `stopCounts()` and `countersJson()` =
   `{cap_hits, scope, stops: {class: {max_tokens, sent, stop_unknown}}}`; `capHitsJson()` unchanged.
4. Requested form (src/analysis/adherence/adherence_instrument.cpp `checkRequestedForm`, :596-626): a
   `RequestedForm::sectionOrder` FormField built from the per-section `label_match` that `scoreVsTargets` already
   returns in `sections.detail` (`sectionDetail`, :117-127); compared positions = the shorter list; `fields` keeps its
   three entries; `toJson()` gains `section_order` and `scope`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core only: `include/midigenesis/ai/budget.h`, `include/midigenesis/ai/provider.h`
(`StopReason`, `StructuredResponse::stopReason`), `include/midigenesis/analysis/brief_adherence.h`
**Storage**: none (in-memory ledger, as MG-678)
**Testing**: new program `budget_form_ext_check` (tests/ai/budget/budget_form_ext_check.cpp, scripted mock provider
and fake clock as `budget_mock.h`, planted compiled songs as requested_form_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.r8_375.ac01` (steps, wait, late cancel), `ac02` (section order), `ac03` (scope
statement), `ac04` (truncation counts); `core.r6_cap_hits`, `core.r6_plan_budget_precheck`, `core.r6_requested_form`
(tests/core/CMakeLists.txt:968-974) unchanged and still passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: O(plan size) precheck; no waits in tests (fake clock)
**Constraints**: Qt-free, network-free; labels and numbers only; no CLI command or exit code (MG-678 FR-007)
**Scale/Scope**: about 150 lines in budget.cpp, 40 in adherence_instrument.cpp, one test program

## Constitution Check

- I/II Qt-free, offline core: only mg_core files. PASS
- III Safe optional integrations: nothing sends, retries or switches; retry rule unchanged (MG-678 FR-006). PASS
- V Proportionate verification: one program with four modes; MG-678 tests as regression. PASS
- VI Honest claims: the scope statement says what the checks do not establish. PASS
- VII Privacy: labels, counts, field values. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2648-mg-2648-extends-mg-678-requested-form-completion-check-cap-hit-count/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/budget-form-ext.md
└── checklists/requirements.md, checklists/budget-form-ext.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h                      # PlanBounds, PlanStepLine, PlanWaitLine, codes, lateCancel, StopCount
src/ai/keys/budget.cpp                               # precheck overload, late-cancel mark, stop counters, countersJson
include/midigenesis/analysis/brief_adherence.h       # RequestedForm::sectionOrder, scope
src/analysis/adherence/adherence_instrument.cpp      # section-order finding, scope in toJson
tests/ai/budget/budget_form_ext_check.cpp            # backlog.r8_375.ac01..ac04
tests/privacy_provider.cmake                         # registration
tests/r6/end_user_paths/honesty-reasons.json         # entry for the new driver program if required
```

**Structure Decision**: extend MG-678's files; no new library, no GUI part, no split.

## Complexity Tracking

None.

## Results

Results: backlog.r8_375.ac01 to ac04 passed in gate 32 (cd0451833d), nos. 6254 to 6257. (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log; boxes left open for a re-read)
