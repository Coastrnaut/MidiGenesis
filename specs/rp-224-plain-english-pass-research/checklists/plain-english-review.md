# Review Checklist: Plain-English pass on research living docs (RP-224)

**Purpose**: Unit tests for the requirements text (target list, what "plain English" means, review and diff rules, blockers, no-edit rules)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run) right after generation; fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the target set defined exactly, by id and source (T1..T11 of the RP-189 merge map, section 3), with the excluded records named? [Completeness, Spec §Terms, §FR-001]
- [x] CHK002 Does the spec list every check the acceptance names (terms defined at first use, no regex, no unexplained abbreviation, numbers and claims unchanged)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the baseline's measured fields all named? [Completeness, Spec §FR-004]
- [x] CHK004 Is the content of the reader-review and diff-review records specified (result, failed checks, reviewer, commit)? [Completeness, Spec §FR-005, §FR-006]

## Requirement Clarity

- [x] CHK005 Is "short sentence" quantified? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "regex" defined in words so a non-programmer can spot one, and is quoted frozen text excluded explicitly? [Clarity, Spec §Terms, §Clarifications]
- [x] CHK007 Is "defined at first use" defined (same or next sentence, or a glossary link)? [Clarity, Spec §Terms]
- [x] CHK008 Is "non-writer" defined so the reviewer's eligibility can be decided? [Clarity, Spec §Terms, §Clarifications]
- [x] CHK009 Is "claims unchanged" made concrete (same strength, no new strong verbs, no dropped limitation)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Is the "one glossary" rule consistent between FR-007, the clarifications and the plan (research proposes, MG-1169 owns)? [Consistency, Spec §FR-007]
- [x] CHK011 Do the timing rule (FR-008) and the no-edit rule (FR-010) agree on what may be written now? [Consistency]
- [x] CHK012 Do the success criteria separate what is measurable now (SC-001, 002, 004, 005) from what waits on blockers (SC-003)? [Consistency, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK013 Are rename or merge-away of a target, quoted regex, two-meaning terms, a FAIL review and reformatted tables all covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the treatment of verbatim owner words and literature quotes stated? [Coverage, Spec §FR-009]

## Dependencies, Assumptions and Rules

- [x] CHK015 Are both predecessors (RP-223 per doc, MG-1169) and the extra one (RP-235) named with what each blocks? [Dependency, Spec §Input, §Clarifications]
- [x] CHK016 Is it stated that no build, token, ctest, money or committed script is used? [Assumption, Spec §Assumptions]
- [x] CHK017 Is it stated that the parked documentation system (Sphinx and manual) is not used? [Gap, Spec §Assumptions] (fixed)
- [x] CHK018 Is the owner basis quoted verbatim with its time? [Traceability, Spec §Owner basis]
