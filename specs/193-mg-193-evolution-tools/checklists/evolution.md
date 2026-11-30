# Evolution Tools Requirements Checklist: MG-193 Evolution tools

**Purpose**: Requirements-quality review of budget caps, lineage, deterministic replay, lock safety and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all six tools named with side-effect class and capabilities? [Completeness, Spec Clarifications, contracts/evolution-tools.md]
- [ ] CHK002 - Is every cap (genes, strategies, objectives, population, generations, evaluations, keep, iterations) given a number? [Completeness, Spec Clarifications]
- [ ] CHK003 - Are lineage fields (id, parents, operation, generation, genome, objectives, rejection) fully specified? [Completeness, research D3]
- [ ] CHK004 - Are error codes defined for every refusal class (locks, stale, unknown strategy, region, no surviving candidate, store limit)? [Completeness, contracts Errors]

## Requirement Clarity

- [ ] CHK005 - Is "evaluation" defined so that rejected evaluations count against the budget? [Clarity, Spec Clarifications]
- [ ] CHK006 - Is "deterministic replay" defined with its exception (deadline stop) and its two demonstrations (repeat request, re-apply transaction)? [Clarity, contracts Guarantees]
- [ ] CHK007 - Are selection, recombination and mutation probabilities and rules stated exactly? [Clarity, research D2]
- [ ] CHK008 - Is it stated why catalog mutations and crossovers are previews only (transaction vocabulary)? [Clarity, research D1]

## Requirement Consistency

- [ ] CHK009 - Are objective definitions consistent with MG-192 (sense, band, weight bounds)? [Consistency, data-model.md]
- [ ] CHK010 - Is the ranking statement ("on the stated objectives only") consistent with the no-quality-claim rule? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001..SC-003 be verified from the result alone plus a second run? [Measurability, Spec Success Criteria]
- [ ] CHK012 - Are preview oracles (library calls on copies with the same seed) specified? [Measurability, plan Fixtures and oracles]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are budget smaller than population, all-rejected searches and a full candidate store addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK014 - Is behaviour on a locked part specified for search and for previews? [Coverage, Spec §US1, §US3]
- [ ] CHK015 - Is recovery specified when storing fails after the search (nothing partially stored)? [Recovery, Spec Edge Cases]

## Non-Functional, Security and Dependencies

- [ ] CHK016 - Are time bounds (tool deadline) and result size bounds stated? [Non-Functional, contracts Guarantees]
- [ ] CHK017 - Is the absence of shell, file, network and process capability and of disk writes stated (offline default)? [Security, Spec §FR-007]
- [ ] CHK018 - Are reused libraries named and declared unchanged, with no new dependency or license impact? [Dependency, plan]
- [ ] CHK019 - Is it stated that operators are original and no corpus or trained model is involved? [Provenance, plan Constitution Check]
- [ ] CHK020 - Are evidence requirements (red log, Debug/Release, core-only, goldens limited to added tools) stated? [Evidence, plan Gate]

## Notes

- Items are left unchecked for the lead reviewer.
