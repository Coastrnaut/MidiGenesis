# Requirements Quality Checklist: Engine preconditions in lint and prompts (MG-3793)

**Purpose**: Unit tests for the requirements of MG-3793 (lint compatibility, prompt versioning, offline and no-resend)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied.

## Requirement Completeness

- [x] CHK001 - Are the fields of a lint.engine.precondition finding (track, section, engine, refusal, hint) all specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the de-duplication against lint.register.engine_minimum and against MG-1258 engine-stage errors specified? [Completeness, Spec §FR-002, §FR-006]
- [x] CHK003 - Are the callers that turn the rule on, and those that do not, named? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the role-range source and the engine-limit filter of the prompt block defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "engine minimums" quantified (minimum bars > 1 or span > 12 semitones)? [Clarity, Spec §FR-007]
- [x] CHK006 - Is the condition under which the rule runs (generator-free stages pass within limits) stated? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the listing rule for rulesRun unambiguous? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Do the "reports unchanged" statements agree across FR-004, FR-005, SC-002 and the user story scenarios? [Consistency]
- [x] CHK009 - Do the prompt statements agree across FR-008, FR-009, SC-003 and the Clarifications (version 4 only, versions 1 to 3 and the default unchanged, pins)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..005 objectively measurable with planted plans and pins? [Measurability]
- [x] CHK011 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria]

## Edge Cases

- [x] CHK012 - Are invalid plans, over-limit plans, cells no fallback can write and unmeasurable engines addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and No-Resend

- [x] CHK013 - Is it stated that the lint's compile contacts no provider, stores nothing and changes nothing? [Privacy, Spec §FR-003]
- [x] CHK014 - Is it stated that the prompt block carries no user data and changes no consent, budget, resend or provider-switch rule? [Privacy, Spec §FR-011]
- [x] CHK015 - Is the effect on recorded or approved request bytes (factory approvals, pinned prompts) addressed? [Dependency, Spec §FR-011]
- [x] CHK016 - Is a time bound given for the extra compile? [Non-Functional, Spec §SC-005]
- [x] CHK017 - Is the Qt-free, deterministic constraint stated? [Non-Functional, Spec §FR-010]

## Appended 2026-12-20 (lead decision: plan prompt version 4)

- [x] CHK018 - Is the way a person selects version 4 specified, with its refusals and their effect on saved and sent data? [Completeness, Spec §FR-012]
- [x] CHK019 - Is it stated that the default stays and that a switch needs a measurement? [Scope, Spec §Clarifications]
- [x] CHK020 - Is the proof that the real request carries the block measurable (recorded request digest)? [Measurability, Spec §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
