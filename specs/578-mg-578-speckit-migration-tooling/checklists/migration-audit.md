# Migration Audit Requirements Checklist: MG-578 SpecKit migration tooling

**Purpose**: Reviewer-owned unit tests for the requirements of the Round 3 migration audit (IDs, history preservation, status resets, manifest, validators, evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) · [plan.md](../plan.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked; `/speckit-implement` reads but does not modify these markers. Defaults used (autonomous run): depth Standard, audience lead reviewer, focus history preservation and append integrity.

## Requirement Completeness

- [x] CHK001 - Are the exact ID range, count and ordering requirements stated for both the ledger and the plan sources? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is each plan document's expected ID sub-range specified so a mis-filed feature is detectable? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the manifest header fields and expected values (counts, baseline revision) enumerated? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the list of identity fields that must never change written down in one place and used consistently? [Completeness, Spec §FR-003, §FR-006]
- [x] CHK005 - Are requirements present for pinning each validator change made by the activation commit (real gates, non-mock kinds, owner-review title, plan concatenation, baseline report range)? [Completeness, Spec §FR-011, Research D5]

## Requirement Clarity

- [x] CHK006 - Is "canonical JSON" defined precisely enough that two independent implementations agree? [Clarity, Spec Clarifications]
- [x] CHK007 - Is "status reset" defined for every source/target state pair, including MG-301? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "evidence strictly extends" defined (prefix preservation, minimum one new entry)? [Clarity, Spec §FR-003]
- [x] CHK009 - Is the output vocabulary (`allowed:`, `FAIL:`, final OK/FAILED line) specified so CTest can match it unambiguously? [Clarity, Spec §FR-014]

## Requirement Consistency

- [x] CHK010 - Are the allowed-difference rules consistent between the spec FRs, clarifications and data-model decision table? [Consistency, Spec §FR-003, data-model.md]
- [x] CHK011 - Is the split between activation-time exact equality and current-ledger identity checks for Round 3 records consistent across spec, research D4 and contract? [Consistency, Spec §FR-005, §FR-006]
- [x] CHK012 - Do the non-goals (no ledger/manifest edits, no recording of MG-578) align with the agent rules and the Studio 2.0 "do not re-append" rule? [Consistency, Spec §Non-Goals]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion measurable with a number or a binary repository observation? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Is the minimum set of negative scenarios enumerated so SC-002 cannot be met with fewer classes? [Acceptance Criteria, Spec §FR-010, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are failure requirements defined for unavailable git, missing revision (shallow clone) and unreadable JSON, with a non-passing outcome? [Exception Flow, Spec §Edge Cases, §FR-013]
- [x] CHK016 - Is a plan heading lacking its dependency/slug/scope line covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is legitimate later progress (MG-301, reconciled historical features) covered so the audit does not become a false blocker? [Alternate Flow, Spec §US2]
- [x] CHK018 - Is a re-applied manifest distinguished from a single duplicated ID in the requirements, or intentionally merged? [Coverage, Spec §FR-007]

## Non-Functional Requirements

- [x] CHK019 - Is the performance bound quantified and attributable (including the two invoked validators)? [Clarity, Spec §NFR-002]
- [x] CHK020 - Are offline/no-network and read-only constraints stated as requirements rather than assumptions? [Coverage, Spec §NFR-001]
- [x] CHK021 - Are privacy, keyboard access, human control and durability requirements explicitly marked not applicable for a read-only governance script, rather than silently omitted? [Gap]

## Dependencies and Assumptions

- [x] CHK022 - Is the assumption that CI has full git history recorded with its verification source? [Assumption, Spec §Assumptions]
- [x] CHK023 - Is the dependency on the existing validators (baseline digest check, ledger validate) and their own authority documented without duplicating them? [Dependency, Spec §FR-008]
- [x] CHK024 - Is the provenance of the implementation (activation commit de63700, not this feature) stated so evidence is not misattributed? [Traceability, Spec §Background]

## Notes

- Reviewer: lead. Leave unchecked until reviewed.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; audit rules cross-checked; lead extended them to accept newer-gate re-records and annotation-only notes with negative tests.
