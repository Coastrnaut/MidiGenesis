# Routes Requirements Quality Checklist: form review from the studio command line and over MCP (MG-4172)

**Purpose**: Unit tests for the written requirements of the two read-only routes to the MG-214 form review
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means a reader judged the requirement text to meet the item; it does not mean the work is done.
Boxes are left open for a reader (lead ruling).

## Ownership (AC-1)

- [ ] CHK001 - Does the spec name each id it read as a possible owner and say why each does not own this surface? [Completeness, Spec §Ownership decision]
- [ ] CHK002 - Is the decision that MG-920's command stays unchanged stated as a requirement, not only as a note? [Consistency, Spec §FR-008]

## Equality with the library (AC-3)

- [ ] CHK003 - Is "unchanged" defined precisely enough to check: which member is compared and against which library output? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK004 - Is the input each route gives the library specified (song version, plan, intent constraints, names), so the expected review is fixed? [Completeness, Spec §Clarifications, Assumptions]
- [ ] CHK005 - Are the cases where the two routes may differ by design stated, and is SC-001 limited to the case where they must agree? [Consistency, Spec §SC-001, Clarifications]
- [ ] CHK006 - Is a field-dropping copy named as a fault the requirements must catch on each route? [Measurability, Spec §SC-004]

## Offline and read-only

- [ ] CHK007 - Is "offline" stated measurably (requests sent, cost recorded) rather than as an adjective? [Measurability, Spec §FR-005, §SC-003]
- [ ] CHK008 - Is "read only" stated for everything a route could change (song, versions, candidates, settings) and measured? [Completeness, Spec §FR-006, §SC-003]
- [ ] CHK009 - Is the provider-only commentary field's offline value stated? [Clarity, Spec §Assumptions]

## Names (MG-3551)

- [ ] CHK010 - Do the requirements say which track and section names the MCP answer uses, consistent with the other MCP score tools? [Consistency, Spec §Clarifications]
- [ ] CHK011 - Is the name rule for the command route stated, or is its absence explained? [Gap]

## Failure codes

- [ ] CHK012 - Is a stable code given for every failure each route can report (no sections, unknown song, project, candidate, unopened project)? [Completeness, Spec §FR-007]
- [ ] CHK013 - Is it stated that no partial review is returned with any failure? [Clarity, Spec §FR-007]
- [ ] CHK014 - Is the command's exit code class for a song with no sections specified? [Gap, Spec §FR-007]

## Output shape and catalogue

- [ ] CHK015 - Are both result envelopes specified member by member? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK016 - Is the command's text form specified line by line, and is it marked a reading aid rather than the record? [Clarity, Spec §Clarifications]
- [ ] CHK017 - Is each section's first bar stated as 1-based in both routes? [Clarity, Spec §FR-004]
- [ ] CHK018 - Do the requirements say where the command and the tool are listed, with input and output descriptions? [Completeness, Spec §FR-009]
- [ ] CHK019 - Is it stated whether the new MCP tool is offered to the per-role curated tool subsets? [Gap]

## Scenarios and edge cases

- [ ] CHK020 - Do the acceptance scenarios cover the head version, a candidate, and the unknown-id cases? [Coverage, Spec §US2]
- [ ] CHK021 - Are the edge cases of empty sections, unmeasurable similarity and a locked song addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK022 - Is the version the command reviews (branch and default) stated? [Clarity, Spec §FR-001]
- [ ] CHK023 - Is the size behaviour of an unpaged MCP answer for a long song stated? [Edge Case, Spec §Clarifications]
- [ ] CHK024 - Does at least one acceptance scenario go the person's way (the real command line or the MCP server)? [Coverage, Spec §US1, §US2]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
