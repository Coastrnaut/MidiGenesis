# Privacy and Provider Requirements Checklist: MG-2871 Truncation diagnosis

**Purpose**: Review the quality of the diagnosis, fallback and record requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are all four statuses and all four cause codes listed with the condition for each? [Completeness, Spec §FR-001, §FR-002, §FR-004]
- [x] CHK002 Is the interrupted material defined for cut-off and for complete replies? [Completeness, Clarifications]
- [x] CHK003 Are the batch totals and the per-brief entries specified? [Completeness, Spec §FR-005]
- [x] CHK004 Are the fallback supply, source, identity and limits fields all defined, with the wording for unknown values? [Completeness, Spec §FR-007]
- [x] CHK005 Are the five stage names and their fixed order specified? [Completeness, Spec §FR-008, Clarifications]

## Requirement Clarity

- [x] CHK006 Is "nearly all reasoning" quantified with a threshold? [Clarity, Clarifications]
- [x] CHK007 Is the reasoning share line's wording and rounding fixed? [Clarity, Spec §US3 AS4, Clarifications]
- [x] CHK008 Is "route-ok plan" and "reached assignment" clear enough to decide which briefs get role entries? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK009 Do status and cause stay separate fields across FR-001, FR-004 and the Clarifications? [Consistency]
- [x] CHK010 Is the delivered_partial rule consistent between US1 AS1 and FR-002 (recoverable yes and no)? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK011 Are replies without usage, with 0 output tokens and stages that did not happen covered? [Coverage, Edge Cases]
- [x] CHK012 Is a normally ended long reply covered (never partial)? [Coverage, Edge Cases]
- [x] CHK013 Is a resumed project with repeated lineages covered with a count? [Coverage, Spec §FR-006, §SC-003]

## Privacy and Honesty

- [x] CHK014 Is it stated that no reply text, key or account detail appears in any diagnosis or line? [Security, Edge Cases]
- [x] CHK015 Does the fallback record forbid claiming notes when only commentary was supplied? [Honesty, Spec §US3 AS2]
- [x] CHK016 Is an unnamed model reported as `unknown` rather than inferred? [Honesty, Spec §FR-007]

## Acceptance Criteria and Scope

- [x] CHK017 Does each CTest name the planted wrong diagnoses it must reject? [Measurability, Spec §FR-009, §SC-004]
- [x] CHK018 Are the parts not delivered by this id named as splits? [Scope, Assumptions]

## Notes

- Items are reviewed after generation and before `/speckit-analyze`.
