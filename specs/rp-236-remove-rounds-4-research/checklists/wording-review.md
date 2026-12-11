# Review Checklist: research CLAUDE.md section wording (RP-236)

**Purpose**: Unit tests for the requirements text (wording completeness, quotes kept, no patterns, ownership)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run) right after generation; fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the research section's start and end defined so the scope cannot drift into engineering's sections? [Completeness, Spec §Terms]
- [x] CHK002 Are all required parts of the output file listed (text, change table, kept names, commit message, drafted-against commit)? [Completeness, Spec §FR-006]
- [x] CHK003 Are the blockers for the edit, the commit and the confirmation each named? [Gap, Spec §FR-007] (fixed)

## Requirement Clarity

- [x] CHK004 Is "live planning use" defined with examples, separate from historical names? [Clarity, Spec §Terms]
- [x] CHK005 Is the replacement vocabulary fixed to the owner's own words? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "survive in meaning" measurable (bullet count kept, each change listed)? [Measurability, Spec §FR-003, §SC-002]

## Requirement Consistency

- [x] CHK007 Does the no-pattern rule (FR-005) agree with keeping the test step (pointer to the Gates rule, no copy)? [Consistency, Spec §FR-005, §Clarifications]
- [x] CHK008 Does keeping dated quotes verbatim (FR-004) agree with zero live round words (FR-002)? [Consistency]
- [x] CHK009 Is the scope consistent with section ownership (research section only; engineering sections left to B30)? [Consistency, Spec §Clarifications]

## Scenario and Edge Coverage

- [x] CHK010 Are paths with a round word, dated quotes, and a section changed before apply covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK011 Is it stated that MG-1164 is not done and RP-233 is not recorded done? [Assumption, Spec §Assumptions]
- [x] CHK012 Is the owner basis quoted verbatim with times? [Traceability, Spec §Owner basis]
