# Money-Safety Requirements Checklist: MG-1079 amendment 003, one durable budget journal

**Purpose**: Unit tests for the requirements text of the durable budget journal (reviewer, before implement)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all four crash points named with the state each recovers to? [Completeness, Spec §FR-005]
- [ ] CHK002 Is every write failure mode (open, short write, flush, disk full) given its own code and a no-send rule? [Completeness, Spec §FR-004]
- [ ] CHK003 Are all settlement outcomes listed with their charge and pot/key effect? [Completeness, Spec §FR-003b, §FR-007]
- [ ] CHK004 Are the block-reservation surfaces MG-1150 needs (reserve, release, read-out, stable codes) each stated as a requirement? [Completeness, Spec §FR-008..FR-010]
- [ ] CHK005 Is the B2 exact-binary zero-send run stated with where its record goes? [Completeness, Spec §FR-016]

## Requirement Clarity

- [ ] CHK006 Are S, H, R, kappa, pot and global operating cap defined in terms a reader can compute? [Clarity, Spec Clarifications]
- [ ] CHK007 Is "atomic" made concrete (which steps the lock covers, its scope and its wait bound)? [Clarity, Spec §FR-003]
- [ ] CHK008 Is the rounding rule for worst case and cost exact (direction and how often)? [Clarity, Spec §FR-003a]
- [ ] CHK009 Is "quarantined" defined (where the line goes, what is reported, how its amount is counted)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK010 Do the journal's refusal codes map consistently onto MG-1079's existing `budget.*` codes for the validation tool? [Consistency, Spec §FR-013]
- [ ] CHK011 Is the uncertain-request rule consistent with MG-1079 FR-003 and FR-007 (never resent, charged at worst case)? [Consistency, Spec §FR-003b, US3]
- [ ] CHK012 Is the block rule the same formula as MG-1150 FR-006 (pot rule, global cap, headroom)? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK013 Are the success criteria countable (repetitions, fault counts, send count)? [Measurability, Spec §SC-001..SC-006]
- [ ] CHK014 Does every acceptance-test item of the amendment draft appear in the test requirement? [Traceability, Spec §FR-015, ../003.md]

## Scenario and Edge Coverage

- [ ] CHK015 Are the exact-fit and one-micro-USD-short boundaries both specified? [Edge Case, Spec US1]
- [ ] CHK016 Is overflow handling specified for every sum and product? [Edge Case, Spec §FR-011]
- [ ] CHK017 Are a killed lock holder and two path spellings of one journal covered? [Edge Case, Spec Edge Cases]
- [ ] CHK018 Is a 429 distinguished from a spend refusal, including that a 429 never switches keys? [Coverage, Spec §FR-007, Clarifications]

## Non-Functional, Privacy and Scope

- [ ] CHK019 Do the requirements say what a journal line may and may not contain (no prompts, keys or owner quotes)? [Privacy, Gap]
- [ ] CHK020 Is the zero-send and no-key-file rule stated for all tests? [Coverage, Spec §FR-015]
- [ ] CHK021 Is the edit to the shared validation tool bounded (which part changes, records byte-identical)? [Scope, Spec §FR-013, Clarifications]
- [ ] CHK022 Is the Qt-free, offline placement stated? [Constraint, Spec §FR-012]
- [ ] CHK023 Is the behaviour with a binary that does not use the journal (writing the same spend file) defined? [Assumption, Gap]

## Notes

- `/speckit-implement` reads this file; the reviewer ticks items before implement (CLAUDE.md, lesson 2026-12-03).
