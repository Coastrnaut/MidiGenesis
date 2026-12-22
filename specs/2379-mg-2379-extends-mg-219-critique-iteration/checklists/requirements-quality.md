# Requirements Quality Checklist: MG-2379 critique iteration policies

**Purpose**: Unit tests for the requirements writing of MG-2379 (opt-in defaults, decision order, planted faults, model-text independence, offline)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the default (off) value of every new policy stated, with its valid range? [Completeness, Spec §FR-008, Plan D1]
- [x] CHK002 - Is the exact reason text for each new rejection specified? [Completeness, Contract]
- [x] CHK003 - Is the content of the obligation set (finding and resolving round) and its order specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the result when no round was accepted specified for the minimal candidate? [Edge Case, Spec §US1]

## Requirement Clarity

- [x] CHK005 - Is "collateral" defined by a rule over note ids, bars and tracks? [Clarity, Spec §Edge Cases, Clarifications]
- [x] CHK006 - Is "new finding" identity (metric, track, first bar, bar count) and its severity scale defined? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "dominated" defined over named objectives with a direction? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "the same final load" given a precision (6 decimals)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 - Is the order of rejection reasons the same in the Clarifications, FR-009 and plan D3? [Consistency]
- [x] CHK010 - Do the JSON fields named in the Clarifications match the contract and data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Does each ac test name the planted fault that must make it fail? [Measurability, Spec §SC-002]
- [x] CHK012 - Is model-text independence stated as a comparison of named outputs (accepted flags, reasons, obligations, revision)? [Measurability, Spec §US3]

## Non-Functional Requirements

- [x] CHK013 - Are offline operation, fake providers only, and 0 USD stated? [Completeness, Spec §SC-003]
- [x] CHK014 - Is byte-identical default JSON stated as a requirement? [Completeness, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK015 - Is the AC-4 split recorded with its reason? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the lower-is-better assumption about objectives recorded? [Assumption, Spec §Assumptions]
