# Routes Requirements Quality Checklist: form review from the studio command line and over MCP (MG-4172)

**Purpose**: Unit tests for the written requirements of the two read-only routes to the MG-214 form review
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means a reader judged the requirement text to meet the item; it does not mean the work is done.
Boxes are left open for a reader (lead ruling).

## Ownership (AC-1)

- [x] CHK001 - Does the spec name each id it read as a possible owner and say why each does not own this surface? [Completeness, Spec §Ownership decision] (right, rechecks/round3-boxes-l.md: lines 41-50, each with its reason)
- [x] CHK002 - Is the decision that MG-920's command stays unchanged stated as a requirement, not only as a note? [Consistency, Spec §FR-008] (right, rechecks/round3-boxes-l.md: FR-008)

## Equality with the library (AC-3)

- [x] CHK003 - Is "unchanged" defined precisely enough to check: which member is compared and against which library output? [Clarity, Spec §FR-003, Clarifications] (right, rechecks/round3-boxes-l.md: FR-003 and Clarifications 1, member `review` against the library's JSON form)
- [x] CHK004 - Is the input each route gives the library specified (song version, plan, intent constraints, names), so the expected review is fixed? [Completeness, Spec §Clarifications, Assumptions] (right, rechecks/round3-boxes-l.md: Clarifications 4 and 5, Assumptions 2, FR-010; the plan is not named, but the review does not read it)
- [x] CHK005 - Are the cases where the two routes may differ by design stated, and is SC-001 limited to the case where they must agree? [Consistency, Spec §SC-001, Clarifications] (right, rechecks/round3-boxes-l.md: Clarifications 5, SC-001 in brackets)
- [x] CHK006 - Is a field-dropping copy named as a fault the requirements must catch on each route? [Measurability, Spec §SC-004] (right, rechecks/round3-boxes-l.md: SC-004 "on each route")

## Offline and read-only

- [x] CHK007 - Is "offline" stated measurably (requests sent, cost recorded) rather than as an adjective? [Measurability, Spec §FR-005, §SC-003] (right, rechecks/round3-boxes-l.md: SC-003 "0 requests", FR-005 "no cost is recorded")
- [x] CHK008 - Is "read only" stated for everything a route could change (song, versions, candidates, settings) and measured? [Completeness, Spec §FR-006, §SC-003] (right, rechecks/round3-boxes-l.md: FR-006; SC-003 as narrowed: no existing file of the song folder changed, renamed or removed; reader GG A9 at 63b4f22ff5 judged the narrowed SC-003 right)
- [x] CHK009 - Is the provider-only commentary field's offline value stated? [Clarity, Spec §Assumptions] (right, rechecks/round3-boxes-l.md: Assumptions 3)

## Names (MG-3551)

- [x] CHK010 - Do the requirements say which track and section names the MCP answer uses, consistent with the other MCP score tools? [Consistency, Spec §Clarifications] (right, rechecks/round3-boxes-l.md: FR-010, Clarifications 5)
- [x] CHK011 - Is the name rule for the command route stated, or is its absence explained? [Gap] (right, rechecks/round3-boxes-l.md: FR-010)

## Failure codes

- [x] CHK012 - Is a stable code given for every failure each route can report (no sections, unknown song, project, candidate, unopened project)? [Completeness, Spec §FR-007] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: by reading only, at acc3e44409 studio_host.cpp:74 `ws.cli.not_found` and :76 `ws.cli.not_workspace`, exit 3; service.cpp:56 `ws.service.branch`, exit 2; no run has confirmed the three codes yet; first reading wrong: "the studio family's usual codes")
- [x] CHK013 - Is it stated that no partial review is returned with any failure? [Clarity, Spec §FR-007] (right, rechecks/round3-boxes-l.md: last sentence of FR-007)
- [x] CHK014 - Is the command's exit code class for a song with no sections specified? [Gap, Spec §FR-007] (right, rechecks/round3-boxes-l.md: FR-007 "exit code 5")

## Output shape and catalogue

- [x] CHK015 - Are both result envelopes specified member by member? [Completeness, Spec §FR-001, §FR-002] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: five members in FR-001 and Clarifications 1, as the command writes them; three in FR-002, as in inspection_tools.cpp:561; first reading wrong: the fifth member `text` was missing)
- [x] CHK016 - Is the command's text form specified line by line, and is it marked a reading aid rather than the record? [Clarity, Spec §Clarifications] (right, rechecks/round3-boxes-l.md: Clarifications 2, "a reading aid only")
- [x] CHK017 - Is each section's first bar stated as 1-based in both routes? [Clarity, Spec §FR-004] (right, rechecks/round3-boxes-l.md: FR-004, which covers both routes)
- [x] CHK018 - Do the requirements say where the command and the tool are listed, with input and output descriptions? [Completeness, Spec §FR-009] (right, rechecks/round3-boxes-l.md: FR-009)
- [x] CHK019 - Is it stated whether the new MCP tool is offered to the per-role curated tool subsets? [Gap] (right, rechecks/round3-boxes-l.md: last sentence of FR-009)

## Scenarios and edge cases

- [x] CHK020 - Do the acceptance scenarios cover the head version, a candidate, and the unknown-id cases? [Coverage, Spec §US2] (right, rechecks/round3-boxes-l.md: US2-AC1, AC2, AC3)
- [x] CHK021 - Are the edge cases of empty sections, unmeasurable similarity and a locked song addressed? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 1, 2 and 5)
- [x] CHK022 - Is the version the command reviews (branch and default) stated? [Clarity, Spec §FR-001] (right, rechecks/round3-boxes-l.md: FR-001)
- [x] CHK023 - Is the size behaviour of an unpaged MCP answer for a long song stated? [Edge Case, Spec §Clarifications] (right, rechecks/round3-boxes-l.md: Clarifications 3)
- [x] CHK024 - Does at least one acceptance scenario go the person's way (the real command line or the MCP server)? [Coverage, Spec §US1, §US2] (right, rechecks/round3-boxes-l.md: US1-AC1, US2-AC1)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
