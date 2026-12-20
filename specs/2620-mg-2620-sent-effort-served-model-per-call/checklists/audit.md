# Audit Requirements Checklist: Sent effort and served model joined per call

**Purpose**: Review the quality of the MG-2620 requirements for the per-call audit record before tasks and analyze
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all fields that make up the per-call join named (served model, requested model, selection, pin, effort)? [Completeness, Spec §FR-004]
- [ ] CHK002 Is the source of the effort value defined for each provider kind that sends one (Claude, local)? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 Is the value for providers that send nothing (mock, replay, offline) specified? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Is the documented field list named as a place that must change with the record? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "actually sent" defined by a concrete boundary (handed to the transport) rather than by configuration? [Clarity, Spec §US2, Research D2]
- [ ] CHK006 Is the representation of "none sent" unambiguous (null, not empty or guessed)? [Clarity, Spec §US1-3]
- [ ] CHK007 Is "served model" distinguished from "requested model" with the rule for when the latter is written? [Clarity, Spec §US1-1, §US1-2]

## Requirement Consistency

- [ ] CHK008 Is the request-hash rule consistent with adding the new field (hash unchanged)? [Consistency, Clarifications Q1]
- [ ] CHK009 Are the AC-1 scope and the split items (AC-2..AC-4) stated consistently in Input and Assumptions? [Consistency, Spec §Input, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 Does SC-001 name the exact cases and values checked? [Measurability, Spec §SC-001]
- [ ] CHK011 Is there a criterion showing the check would fail without the change? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the transport-failure-after-hand-over case covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is the refusal-before-hand-over case covered? [Coverage, Spec §US2-3]
- [ ] CHK014 Is reading an older audit without the field covered? [Coverage, Spec §US1-5, §FR-005]
- [ ] CHK015 Is the Claude Code program route's own record explicitly left out of scope? [Coverage, Spec §Edge Cases]

## Privacy and Non-Functional

- [ ] CHK016 Is it stated that no prompt, key or request text enters the record, with a bound on the value? [Security, Spec §FR-007]
- [ ] CHK017 Is it stated that the answer's sent-effort value is never serialised to a provider or shown as model text? [Security, Spec §Key Entities]
- [ ] CHK018 Is the rule that tests use scripted providers and loopback mocks only stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
