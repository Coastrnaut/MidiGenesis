# Review Checklist: Regex removal audit (RP-227)

**Purpose**: Unit tests for the requirements text (inventory completeness, dispositions, no-pattern rule, routing, replacement proof)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run) right after generation; fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Are both sources of regex (Python sites and typed patterns in docs) required in the inventory? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Are files that import the module without calling it covered by a requirement, not only a clarification? [Gap, Spec §FR-001] (fixed)
- [x] CHK003 Are all four dispositions defined, each with its route? [Completeness, Spec §Terms]
- [x] CHK004 Is a hand-off per engineering route required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "typed pattern" defined by the tools and options that read patterns, in words? [Clarity, Spec §Terms]
- [x] CHK006 Is "identical results" defined (same verdicts and printed output on planted pass and fail inputs)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "research living doc" defined by owner and class, so the zero target is countable? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the routes match the allocation (MG-1164 for commands, MG-1166 for checkers) and RP-226's route for experiment scripts (MG-1170)? [Consistency, Spec §Context, §Terms]
- [x] CHK009 Does the no-pattern rule (FR-003) agree with the inventory needing to be checkable (file and line instead of text)? [Consistency, Spec §FR-003, §Clarifications]
- [x] CHK010 Are the docs/lab script dispositions consistent with RP-225's eligibility? [Consistency, Spec §Assumptions]

## Scenario and Edge Coverage

- [x] CHK011 Are frozen quotes, history-only mentions, renamed imports, repeated commands and port-list files covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is CLAUDE.md's research section handled (by RP-236) rather than left out silently? [Coverage, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK013 Are blockers for each kind of replacement named (no-edit rule, RP-225 blockers, MG-1164)? [Dependency, Spec §FR-006]
- [x] CHK014 Is it stated that no build, token, ctest or money is used? [Assumption, Spec §Assumptions]
- [x] CHK015 Is the owner basis quoted verbatim with its time? [Traceability, Spec §Owner basis]
