# Authorship and Provenance Requirements Checklist: MG-4146

**Purpose**: Unit tests for the requirements of MG-4146 (who is named as author and approver, old versions, tests on the
person's way)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/authorship.md](../contracts/authorship.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "AI work" defined for every candidate source (ai_verb, variant, tool, autonomy) and for a named provider? [Completeness, Spec §Clarifications Q2]
- [x] CHK002 - Are the provider profile names fixed for each write path (candidate apply, Create)? [Completeness, Spec §FR-001, §FR-003, data-model.md]
- [x] CHK003 - Is the reading of an old approval defined for all outcomes (AI work, not AI work, candidate missing, candidates unreadable)? [Completeness, Spec §Clarifications Q5-Q6, §Edge Cases]
- [x] CHK004 - Is it stated which readers apply the old-version reading and which print stored fields as stored? [Completeness, Spec §FR-007, §Assumptions]
- [x] CHK005 - Is a test on the person's way named for every AC, including chart repair and MCP chart patch? [Completeness, Spec §Clarifications Q7, §FR-008]

## Requirement Clarity

- [x] CHK006 - Is the stored label rule specific (characters, length, empty, key-like)? [Clarity, Spec §Clarifications Q3, contracts/authorship.md]
- [x] CHK007 - Is it unambiguous which old versions the reading applies to (approval, no provider, reason naming a candidate)? [Clarity, Spec §Clarifications Q5]
- [x] CHK008 - Is the shown form of `unknown-model` specified for the export and the roll? [Clarity, Spec §FR-005, contracts/authorship.md]

## Requirement Consistency

- [x] CHK009 - Is the approver/author split the same in FR-001, the data model and the contract (person approves, model named)? [Consistency]
- [x] CHK010 - Does the export rule for unknown authors (no mark) agree between the Clarifications, US4 and the data model? [Consistency, Spec §US4]
- [x] CHK011 - Do the person's unsaved edits keep their existing meaning alongside the new readings? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Can "stored records are never rewritten" be measured (records byte-identical before and after reading)? [Measurability, Spec §SC-004]
- [x] CHK013 - Is each success criterion stated as counts that the planted tests can check (100% / 0, 3 of 3, one fault per AC)? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the MCP stage and the person's apply named as two steps (MCP never applies)? [Coverage, Spec §US2]
- [x] CHK015 - Is the refused apply (stale, altered) covered with "nothing stored"? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the Create change bounded (notes, sections and chart source unchanged)? [Coverage, Spec §Clarifications Q4]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Is the offline rule stated (mock backends only, no provider call, nothing sent)? [Non-Functional, Spec §FR-008, §Assumptions]
- [x] CHK018 - Are the exclusions (undo, the candidate store's records: another slot) and the repair model label left for later documented? [Assumption, Spec §Assumptions]
- [x] CHK019 - Are the dependencies (MG-2887, MG-1225, MG-1567, MG-3590, MG-3596/3597) named? [Dependency, Spec §Input]

## Notes

- Judged item by item on 2026-12-22 against spec.md, plan.md, data-model.md and contracts/authorship.md. Items that failed
  at first and were fixed in the spec before ticking: CHK002 (FR-003 now names the profile `ai_verb.create`), CHK004 (an
  assumption now says `studio revision show`, the history and the Approvals list print stored fields as stored), CHK005
  (the test list now names `studio chart repair`, the MCP server and the roll view), CHK014 (US2 scenario 2 now says the
  person applies in the candidate list).
- `/speckit-implement` reads these markers and does not change them.
