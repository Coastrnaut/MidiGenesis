# Research Requirements Quality Checklist: MG-583 AI-first onboarding research

**Purpose**: Unit tests for the requirements of the MG-583 research note, register additions and checker
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead judged the requirement quality satisfied; it does not mean the
work is done. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Are all seven research topics enumerated with a stable identifier that the decision table can reference? [Completeness, Spec §FR-001, Data model §Topic]
- [x] CHK002 - Are all five owner decisions listed verbatim as inputs, separate from findings? [Completeness, Spec §Owner decisions]
- [x] CHK003 - Are the required register fields for each new source listed completely (including limits, design hypothesis, alternatives, test)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the research-review inventory requirement stated for every new source? [Completeness, Spec §FR-005]
- [x] CHK005 - Are the AI error states the research must cover enumerated (no key, rejected key, offline, rate limit, overload, model unavailable, LM Studio absent or unloaded, consent declined, budget exhausted)? [Completeness, Spec §Error states]
- [x] CHK006 - Does the spec require the API fields MG-588 needs (model list order, model line, lifecycle, context window, max output) to be named with their source? [Completeness, Spec §US3]

## Requirement Clarity

- [x] CHK007 - Is "how verified" constrained to a closed set of kinds with a concrete artefact? [Clarity, Spec §FR-011]
- [x] CHK008 - Is "primary or official source" defined clearly enough to exclude blogs and secondary summaries while admitting NN/g as owner-named? [Clarity, Spec §FR-010, Assumptions]
- [x] CHK009 - Is "fabricated user research" defined by observable phrases the checker can test? [Clarity, Clarifications]
- [x] CHK010 - Is the allowed source-ID range (S990..S999, S1000..S1009) unambiguous for both register checkers? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK011 - Is OD-R4-1 (offer an LLM by default) reconciled with the existing offline-default rule by naming the owning feature rather than silently overriding it? [Conflict, Spec §Edge Cases]
- [x] CHK012 - Are decision owners restricted to Round 4 features consistently between spec, data model and contract? [Consistency, Data model §Decision row]
- [x] CHK013 - Does reusing registered sources (FR-006) stay consistent with the minimum count of new sources (SC-003)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 - Are SC-001..SC-005 each measurable by the checker or a named CTest? [Measurability, Spec §Success Criteria]
- [x] CHK015 - Is the negative self-test's pass condition (all mutations rejected) explicitly defined? [Measurability, Contract]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are requirements defined for a source that could not be fetched (not registered, no claim from memory)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are contradictions between sources required to be recorded in the limits? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the case of missing model metadata (null context window or max output) covered by a decision with an announced fallback? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Are no-network requirements stated for both research time (read-only fetches, no provider calls) and test time? [Coverage, Spec §NFR-002, §FR-010]
- [x] CHK020 - Are privacy requirements explicit (no key text, no e-mail addresses, no user-profile paths, paraphrase only)? [Coverage, Spec §Data ownership]
- [x] CHK021 - Are keyboard-access requirements for the designed panels, tabs and palette carried into decisions (one-step switching, shortcuts)? [Coverage, Gap]
- [x] CHK022 - Is a checker runtime bound stated? [Clarity, Spec §NFR-001]

## Dependencies and Assumptions

- [x] CHK023 - Is the MG-582 dependency and the binder divergence documented with the merge expectation for the shared checker lines? [Dependency, Spec §Dependency and divergence]
- [x] CHK024 - Is regression coverage of the existing register and review checkers required after their ID and feature ranges change? [Coverage, Spec §NFR-003]
- [x] CHK025 - Is the assumption that NN/g is practitioner research (not peer-reviewed) recorded as a limit? [Assumption, Spec §Assumptions]

## Notes

- Left unchecked for the lead (worktree agent rules).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; documented research and design; no user research claimed
