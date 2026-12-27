# Implementation Plan: Every planned musical unit counted once, and possibly processed requests held (MG-2354)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: a new Qt-free module `mg::ai` outcome tally (include/midigenesis/ai/outcome_tally.h,
src/ai/provider/outcome_tally.cpp, globbed by src/CMakeLists.txt:19) with `classifyUnitOutcome` (six groups) and
`tallyOutcomes(plannedNames, outcomes)` (denominator = planned names, missing → not attempted, unknown or duplicate →
`outcome.tally_invalid`). One caller is wired now: `tallyBatch` over `BatchCollected` (include/midigenesis/ai/batch_send.h:129),
where a caller-supplied check says whether each item's music was validated and stored.

AC-2: the resend rule already holds in code (`isAutoResendable` and `validateRetryPolicy` in
src/ai/provider/resilience.cpp:30/45, `decideRetry` line 66). This feature pins it with a table test and records the
corrected wording (FR-005) that supersedes MG-177 FR-006. It adds the held mark: `ProviderFailure.held` (bool, default
false) in include/midigenesis/ai/provider.h:146 and `bool possiblyProcessed(const ProviderFailure&)` in resilience.h/.cpp;
`BudgetedProvider::send` (src/ai/keys/budget.cpp:549-552), on the not-retried path, sets `held` and appends the hold
text when the attempt was sent (`ledger_.attempts().back().sent`) and `possiblyProcessed` holds. The durable MG-372
policy (`mg::ws::classifyFailure`, src/workspace/retry_policy.cpp:40-80) is unchanged; a test asserts the containment
rule between the two.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core only (`include/midigenesis/ai/provider.h`, `resilience.h`, `budget.h`,
`batch_send.h`, new `outcome_tally.h`; `src/ai/provider/resilience.cpp`, `src/ai/keys/budget.cpp`,
`src/ai/provider/batch_send.cpp`, new `src/ai/provider/outcome_tally.cpp`); no Qt, no network
**Storage**: none (the tally is computed; the held mark lives on the in-memory result)
**Testing**: new program `outcome_denominator_check` (tests/core_standalone/outcome_denominator_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.r8_081.ac01` (tally) and `backlog.r8_081.ac02` (resend table, held mark,
containment); uses `ScriptedModelProvider` and `FaultInjectionProvider` (include/midigenesis/ai/fault_injection_provider.h)
with a fake clock; regression `core.provider_ops`, `core.retry_policy_standalone`, `test_resilience`,
`test_qnam_no_resend` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds; also runs in the Qt-free core build
**Project Type**: Qt-free core library
**Performance Goals**: tally of 10,000 units in well under a second (linear)
**Constraints**: mg_core stays Qt-free and network-free; no prompt, answer or path stored in a tally or a held mark
**Scale/Scope**: about 150 lines of product code, one test program of about 300 lines

## Constitution Check

- I/II Qt-free, offline core: all in mg_core; no network. PASS
- III Safe optional integrations: nothing new is sent; the held mark only explains; no resend, no switch. PASS
- V Proportionate verification: one focused program; existing resilience, budget and retry tests as regression;
  planted revert. PASS
- VI Honest results: the tally never drops a planned unit; mock units are labelled mock. PASS
- VII Privacy: names, groups, kinds and codes only. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2354-mg-2354-extends-mg-177-provider-resilience-privacy-provider-consent/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/outcome-tally.md
└── checklists/requirements.md, checklists/resilience-outcomes.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/outcome_tally.h, src/ai/provider/outcome_tally.cpp   # UnitOutcome, OutcomeGroup, tallyOutcomes
include/midigenesis/ai/provider.h        # ProviderFailure.held
include/midigenesis/ai/resilience.h, src/ai/provider/resilience.cpp         # possiblyProcessed(); comment of the rule
src/ai/keys/budget.cpp                   # BudgetedProvider marks held on the not-retried path
include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp         # tallyBatch()
tests/core_standalone/outcome_denominator_check.cpp, tests/privacy_provider.cmake   # backlog.r8_081.ac01/ac02
```

**Structure Decision**: one small new core module plus additive fields; no new library.

## Splits

- GUI split (studio window slot, new id): show the outcome tally and held units in the studio window and the factory
  view.
- Follow-up callers (new ids when wanted): the full-song runner and factory runs build a tally from their own units.

## Complexity Tracking

None.

## Results (2026-12-22, slot 1, feat/r7-g010-privacy)

Built (Release). backlog.r8_081.ac01/ac02, core.provider_ops and core.retry_policy_standalone pass (core runner); test_resilience, test_qnam_no_resend and test_local_compatible pass (Qt runner, 18/18 run). agent-ninja-product was not run: the lead's slot rules forbid it, and the gate runs the product guards. Wording note for the lead: FR-005 here supersedes MG-177 FR-006 (MG-177's folder is frozen). Proposed splits: a studio tally view, and runners that build tallies.

### Converge table (read 2026-12-22, slot 1)

Test file: tests/core_standalone/outcome_denominator_check.cpp (OD below): tally = backlog.r8_081.ac01, resend = ac02.

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | src/ai/provider/outcome_tally.cpp:17-49 (six groups); OD:114-120 classification rows | met |
| FR-002 | outcome_tally.cpp (kept needs validated and stored); OD tally part | met |
| FR-003 | include/midigenesis/ai/outcome_tally.h:51 tallyOutcomes (unknown, duplicate, 1..10,000 refused with outcome.tally_invalid); OD:123-130 | met |
| FR-004 | OutcomeTally.keptShare over the planned denominator; OD tallyMeetsPlan (:79) | met |
| FR-005 | src/ai/provider/resilience.cpp:30-52 rule table and possiblyProcessed; OD resend part | met (wording note: supersedes MG-177 FR-006) |
| FR-006 | src/ai/keys/budget.cpp:554 held mark and kHeldSuffix; resilience.cpp:77 message; OD heldOk (:216) | met |
| FR-007 | OD:338 containment against workspace classifyFailure | met |
| FR-008 | outcome_tally.cpp:29 refused before sending is never held or sent; OD rows | met |
| FR-009 | tally and mark hold names, groups, kinds and codes only | met |
| FR-010 | test_resilience, test_qnam_no_resend, test_local_compatible, core.provider_ops, core.retry_policy_standalone pass unchanged | met |
| FR-011 | scripted and fault providers only | met |
| SC-001 | OD: 1, 12 and 10,000 units add up | met |
| SC-002 | OD resend part: 1 request for each possibly processed kind under 3 policies | met |
| SC-003 | OD:333-338 containment table | met |
| SC-004 | MG-177/176/372 tests pass | met |
| SC-005 | OD planted cleared mark and success-only tally fail | met |
| US1 AC1-AC4 | OD tally part (missing unit, unknown and duplicate, answered without music, mock labels) | met |
| US2 AC1-AC3 | OD resend part; validateRetryPolicy (resilience.cpp:67) refuses other kinds | met |
| US3 AC1-AC3 | OD heldOk, containment, refused rows | met |

Usage gap: no product caller builds a tally yet (tallyOutcomes and tallyBatch are used by tests only), so a person sees no planned-denominator summary until the proposed splits land (a studio tally view; runners that build tallies).
