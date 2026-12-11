# Jargon Check Requirements Checklist: glossary and maintained docs

**Purpose**: Unit tests for the requirements of MG-1169 (term rule, definitions, README opening, doc list, planted cases, scope boundaries)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [ ] CHK001 - Does the abbreviation rule ("two or more capital letters") cover the spec's own examples X06 and T6, which hold one capital? [Conflict, Spec §FR-005, §FR-002]
- [ ] CHK002 - Is "defined at or before its first use" given a plain recognisable form (expansion with the term in parentheses or the reverse)? [Clarity, Spec §FR-005]
- [ ] CHK003 - Is "prose" defined by what is skipped (code blocks, inline code, link targets, ids, HTML comments)? [Clarity, Spec §FR-006]
- [ ] CHK004 - Is "first section" of a README defined (text before the second heading) in the requirements, not only in a scenario? [Clarity, Spec §FR-007, US2]
- [ ] CHK005 - Is "the allow-list kept beside the glossary" consistent with the Clarifications' location under tests/docs/jargon/? [Consistency, Spec §FR-006, Clarifications]

## Requirement Completeness

- [ ] CHK006 - Are exit codes and the bad-input case (unreadable list, glossary or allow-list) specified? [Gap, Exception Flow]
- [ ] CHK007 - Is the unused-glossary-entry note stated in a requirement, not only in a scenario? [Completeness, US3 scenario 3]
- [ ] CHK008 - Is the initial content of the maintained-doc list stated by a rule (which docs are engineering-owned living docs)? [Completeness, Spec §FR-004, Assumptions]
- [ ] CHK009 - Is the case-sensitivity of glossary lookup and the plural/possessive rule stated in a requirement? [Gap, Edge Cases]

## Requirement Consistency

- [ ] CHK010 - Do FR-010's three planted cases match SC-003's count? [Consistency, Spec §FR-010, §SC-003]
- [ ] CHK011 - Is "round" (FR-002) in the glossary consistent with MG-1184..1195 removing round wording from live files? [Conflict, Spec §FR-002]
- [ ] CHK012 - Is the README scope (outside specs/ and research-owned docs/lab) the same in US2, FR-004 and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Is SC-004 (under 2 minutes) attributed to a named external check rather than this feature's test? [Measurability, Spec §SC-004]
- [ ] CHK014 - Is SC-001 measured on a named commit with a named command? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are capitalised headings and all-caps words that are not abbreviations covered by the allow-list rule? [Coverage, Edge Cases]
- [ ] CHK016 - Are research-owned docs, CLAUDE.md and records explicitly out of scope? [Coverage, Spec §FR-011]

## Non-Functional Requirements

- [ ] CHK017 - Is a run-time bound for the check stated? [Gap, Non-Functional]
- [ ] CHK018 - Is the no-regex rule stated for the check itself and for glossary definitions? [Consistency, Spec §FR-003, §FR-012]

## Dependencies and Assumptions

- [ ] CHK019 - Are MG-1114 (README fold), MG-1164 (named test groups) and RP-224 (research docs) named with their effect? [Dependency, Input]
