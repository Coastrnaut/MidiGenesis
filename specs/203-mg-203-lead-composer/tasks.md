# Tasks: MG-203 Lead composer

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lead-composer-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare the role contract in include/midigenesis/orchestration/role.h: `RoleProfile`, `builtinRoleProfiles` (lead_composer, music_theorist, melody_specialist), `findRoleProfile`, `ProviderBudget` (maxCalls 1, maxOutputTokens 1024, maxPromptBytes 8192, maxMillis 60000), `RoleContext`, `ProvenanceSource`, `Provenance` with `label()`, `provenanceToJson`, `promptMinimizationViolation`, `ProviderAnswer`, `askProvider` (FR-008, FR-011)
- [X] T002 Declare include/midigenesis/orchestration/lead_composer.h: `EnergyShape` (arch, build, wave, steady, late_climax), `CompositionBrief` (tempo 20..300, duration 2..1200 s, meter numerator 1..32 and denominator 1/2/4/8/16/32), `PlannedSection`, `LeadPlan`, `LeadResult`, `planComposition`, `leadProposal`, `briefConstraintRequest`, `CheckStatus`, `ConstraintCheck`, `checkIntent` (FR-001..FR-007)

## Phase 2: User Story 1 - Long-form plan (P1)

**Independent test**: 5-minute trance brief compiles, duration within tolerance, contiguous sections, climax in the last 40%.

- [X] T003 [US1] Write failing tests `durationsCompile` (30 s, 2, 5, 10, 20 min: compile OK, planned seconds within max(5%, one 4-bar group), section bars multiples of 4 in 4..32, contiguous from 0, total == compiled score bars, <= 64 sections), `twentyMinutesHasReturns` (>= 2 chorus sections), `energyShapes` (5 predicates), `climaxPlacement`, `deterministic` (same brief+seed identical canonical plan; seed changes only the hook) in tests/unit/test_orch_lead_composer.cpp (FR-001..FR-004, FR-010, SC-001)

## Phase 3: User Story 2 - Explicit intent constraints (P1)

- [X] T004 [US2] Write failing tests `explicitFieldsBecomeHardUserConstraints`, `defaultsBecomeSoftLeadConstraints` (owner lead_composer, rationale non-empty), `checkerSatisfied`, `checkerDetectsViolation` (tempo, key, meter, duration, form, exclude mutations), `moodRecorded`, `conflictNoted` (happy + explicit minor key), `textBriefCompiledLocally`, `stagedThroughState` (briefConstraintRequest by user then leadProposal by lead_composer staged and approved through MG-202; nothing changes before approval) in tests/unit/test_orch_lead_composer.cpp (FR-005..FR-007, SC-002)
- [X] T005 [US2] Write failing tests `briefErrors` (unknown genre, artist reference markers, tempo 10/400, duration 1 s / 1300 s, meter 4/3, unknown form type, form too long for duration, excluding all preset roles, unknown key scale) in tests/unit/test_orch_lead_composer.cpp (FR-009, Edge Cases)

## Phase 4: User Story 3 - Optional provider (P2)

- [X] T006 [US3] Write failing tests `offlineNoCalls` (null provider and `ai::OfflineProvider`: offline label, offline provider failure recorded), `mockSuggestionUsed` (ScriptedModelProvider valid JSON: form/narrative applied, label contains "not a real model", hard constraints unchanged, one call), `mockInvalidFallsBack` (bad JSON, schema violation, failure response, explicit brief form wins), `requestMinimized` (last request has no free text, no path or secret strings, maxTokens <= budget), `minimizationGuard` (promptMinimizationViolation flags paths, secrets, oversize), `budgetExhausted` (maxCalls 0 => no call) in tests/unit/test_orch_lead_composer.cpp (FR-008, SC-003)
- [X] T007 Add a lead composer step to tests/core_standalone/orchestration_check.cpp (2-minute brief plans, compiles, stages through the state)
- [X] T008 Record the failing build to .autonomy/evidence/MG-203/red-phase-build.log
- [X] T009 Implement src/orchestration/role.cpp (profiles, provenance labels, minimization guard, askProvider with call/token/time budgets and JSON validation)
- [X] T010 Implement src/orchestration/lead_composer.cpp (brief resolution with MG-064 text compile and artist markers, preset lookup, mood recorded only, target bars, form construction per spec Clarifications, energy shapes, narrative roles, harmony templates with cadence goals, seed hook, ensemble from preset roles with exclusions and energy-gated mutes, MGL document + validateSemantics, constraints, checker, proposal builders, provider suggestion path)

## Phase 5: Polish

- [X] T011 [P] Write docs/orchestration/lead-composer.md (brief, form, energy, narrative, constraints, provider policy, provenance)
- [X] T012 [P] Add the MG-202..205 implementation note to docs/research/round2-musical-intelligence.md (cite existing register entries S017, S043, S044, S062; sources.json and source-register.md unchanged because no register generator exists); run `python -I scripts/research_check.py`
- [X] T013 Run `python -I scripts/threat_check.py`, `python -I scripts/arch_check.py` and the native gates (Debug, Release, core-only); evidence under .autonomy/evidence/MG-203/ (SC-004)
- [X] T014 Commit `feat(mg-203): ...` without attribution trailers

## Dependencies

T001, T002 -> tests T003..T007 -> T008 red build -> T009 -> T010 -> T011..T014.

## Parallel opportunities

T011 and T012 alongside each other after T010.

## Implementation strategy

MVP = US1 (offline long-form plan) + US2 (constraints and checker); then the optional provider path (US3).
