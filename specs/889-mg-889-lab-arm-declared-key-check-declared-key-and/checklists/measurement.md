# Measurement Requirements Checklist: Lab arm declared-key check

**Purpose**: Requirements-quality review of the key report (measurement honesty, opt-in no-change guarantee, trace and
routing)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all members of the key report named with their types and null rules? [Completeness, Spec §FR-002]
- [x] CHK002 Is the estimator's configuration (mode, profile, input) stated so the report equals what adherence scored? [Completeness, Spec §Assumptions]
- [x] CHK003 Is the histogram's weighting, bin order, track filter and rounding specified? [Clarity, Spec §FR-002]
- [x] CHK004 Are the P001 inputs (text, prompt id, hints, seed, arms) pinned exactly? [Completeness, Spec §US1, §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "declared key" defined as the constraint set's key in the same form the arm JSON prints? [Clarity, Spec §FR-002]
- [x] CHK006 Is "stored key" defined for a song that does not declare a key? [Clarity, Spec §FR-002]
- [x] CHK007 Are the two candidate causes (a) and (b) defined so the trace can decide between them from the report? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK008 Are `mode_agrees` and `tonic_agrees` defined against the same key (the estimate) in FR-002 and the Clarifications? [Consistency]
- [x] CHK009 Is the no-change guarantee stated the same way in FR-004, US1 scenario 3 and SC-003? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK010 Are no-key prompts, songs without pitched notes and parser-only arms covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is the option's behaviour with `--replay` stated? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is an undefined estimate reported as undefined, never as a guessed key? [Honesty, Spec §Edge Cases]

## Acceptance Criteria and Routing

- [x] CHK013 Is determinism measurable (byte-identical twice)? [Measurability, Spec §SC-002]
- [x] CHK014 Is the trace's location and the form of the routed follow-up (a proposed id, never allocated here) stated? [Completeness, Spec §FR-007, §Clarifications]
- [x] CHK015 Is fixing the cause explicitly out of scope? [Scope, Spec §Assumptions]
- [x] CHK016 Are the offline/no-budget nature and the Qt-free placement stated? [Assumption, Plan §Constitution Check]
