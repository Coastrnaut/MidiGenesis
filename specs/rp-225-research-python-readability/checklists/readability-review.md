# Review Checklist: Research Python readability (RP-225)

**Purpose**: Unit tests for the requirements text (exclusion rules, eligibility, readability checks, equivalence, blockers)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run) right after generation; fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the file set defined exactly (tracked `.py` under docs/lab at a named commit, holdout never listed)? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Are all four "0 diffs" exclusions of the acceptance (frozen/registered, repath-listed, port list) plus hash pins and engineering ownership written as requirements? [Completeness, Spec §FR-003]
- [x] CHK003 Are the census columns listed in full? [Completeness, Spec §FR-001]
- [x] CHK004 Are the readability checks listed in full, including standard library only and `python -I`? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Are "long function" and "branchy function" quantified? [Clarity, Spec §Terms]
- [x] CHK006 Is "hash pin" defined with the prefix length used? [Clarity, Spec §Terms]
- [x] CHK007 Is "byte-identical output" defined to include printed output and output files? [Clarity, Spec §Terms]
- [x] CHK008 Is "still run before X06" decidable from written sources, with a conservative default? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Is the port list in the spec consistent with the allocation row's known list (stats.py, theory reference, round6/tools and blocks, Ableton script)? [Consistency, Spec §Context]
- [x] CHK010 Do the eligibility reasons in FR-002 match the exclusions in FR-003? [Consistency]
- [x] CHK011 Is the "no edits now" rule consistent between Clarifications, FR-007 and FR-009? [Consistency]

## Scenario and Edge Coverage

- [x] CHK012 Are added or removed scripts, pinned-but-unreadable scripts, scripts used by running studies, parse failures and later port-list changes covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the case of output that is not deterministic (timestamps, random draws) covered for the equivalence check? [Gap, Spec §Edge Cases] (fixed)

## Dependencies and Assumptions

- [x] CHK014 Is the dependency on the Round 8 census (R8F35) and its effect on this feature's list stated? [Dependency, Spec §Clarifications, §Assumptions]
- [x] CHK015 Is RP-189's "retire after X06" outcome and its effect on which edits are worth making stated? [Dependency, Spec §Context]
- [x] CHK016 Is it stated that no build, token, ctest or money is used and the scan script is not committed? [Assumption, Spec §Assumptions, §FR-008]
- [x] CHK017 Is the owner basis quoted verbatim with its time? [Traceability, Spec §Owner basis]
