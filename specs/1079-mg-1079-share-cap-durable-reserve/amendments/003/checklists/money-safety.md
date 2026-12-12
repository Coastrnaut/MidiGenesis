# Money-Safety Requirements Checklist: MG-1079 amendment 003, one durable budget journal

**Purpose**: Unit tests for the requirements text of the durable budget journal (reviewer, before implement)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all four crash points named with the state each recovers to? [Completeness, Spec §FR-005]
- [x] CHK002 Is every write failure mode (open, short write, flush, disk full) given its own code and a no-send rule? [Completeness, Spec §FR-004]
- [x] CHK003 Are all settlement outcomes listed with their charge and pot/key effect? [Completeness, Spec §FR-003b, §FR-007]
- [x] CHK004 Are the block-reservation surfaces MG-1150 needs (reserve, release, read-out, stable codes) each stated as a requirement? [Completeness, Spec §FR-008..FR-010]
- [x] CHK005 Is the B2 exact-binary zero-send run stated with where its record goes? [Completeness, Spec §FR-016]

## Requirement Clarity

- [x] CHK006 Are S, H, R, kappa, pot and global operating cap defined in terms a reader can compute? [Clarity, Spec Clarifications]
- [x] CHK007 Is "atomic" made concrete (which steps the lock covers, its scope and its wait bound)? [Clarity, Spec §FR-003]
- [x] CHK008 Is the rounding rule for worst case and cost exact (direction and how often)? [Clarity, Spec §FR-003a]
- [x] CHK009 Is "quarantined" defined (where the line goes, what is reported, how its amount is counted)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK010 Do the journal's refusal codes map consistently onto MG-1079's existing `budget.*` codes for the validation tool? [Consistency, Spec §FR-013a]
- [x] CHK011 Is the uncertain-request rule consistent with MG-1079 FR-003 and FR-007 (never resent, charged at worst case)? [Consistency, Spec §FR-003b, US3]
- [x] CHK012 Is the block rule the same formula as MG-1150 FR-006 (pot rule, global cap, headroom)? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria countable (repetitions, fault counts, send count)? [Measurability, Spec §SC-001..SC-006]
- [x] CHK014 Does every acceptance-test item of the amendment draft appear in the test requirement? [Traceability, Spec §FR-015, ../003.md]

## Scenario and Edge Coverage

- [x] CHK015 Are the exact-fit and one-micro-USD-short boundaries both specified? [Edge Case, Spec US1]
- [x] CHK016 Is overflow handling specified for every sum and product? [Edge Case, Spec §FR-011]
- [x] CHK017 Are a killed lock holder and two path spellings of one journal covered? [Edge Case, Spec Edge Cases]
- [x] CHK018 Is a 429 distinguished from a spend refusal, including that a 429 never switches keys? [Coverage, Spec §FR-007, Clarifications]

## Non-Functional, Privacy and Scope

- [x] CHK019 Do the requirements say what a journal line may and may not contain (no prompts, keys or owner quotes)? [Privacy, Spec §FR-015a]
- [x] CHK020 Is the zero-send and no-key-file rule stated for all tests? [Coverage, Spec §FR-015]
- [x] CHK021 Is the edit to the shared validation tool bounded (which part changes, records byte-identical)? [Scope, Spec §FR-013, Clarifications]
- [x] CHK022 Is the Qt-free, offline placement stated? [Constraint, Spec §FR-012]
- [x] CHK023 Is the behaviour with a binary that does not use the journal (writing the same spend file) defined? [Assumption, Spec §FR-013b]

## Notes

- `/speckit-implement` reads this file; the reviewer ticks items before implement (CLAUDE.md, lesson 2026-12-03).
- Review 2026-12-11 (agent, lead brief): 23/23 met after spec fixes: FR-013a (journal codes mapped to budget.over_share / budget.over_combined, CHK010), FR-013b (spend-file checks stay for non-journal writers, CHK023), FR-015a (what journal lines may hold, CHK019).
