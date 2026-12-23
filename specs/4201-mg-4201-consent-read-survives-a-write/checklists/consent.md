# Consent Store Read Checklist: A consent read survives another program's write (MG-4201)

**Purpose**: requirement quality for the consent store's read retry
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader owns these boxes. `[x]` means the reader judged the requirement well written, not that it is built.
By the lead's rule for new batch Q specs, the author leaves every box open.

## Requirement Completeness

- [x] CHK001 - Does the spec name every read of the store that gets the retry (the early check, the read inside a write, provider lookups)? [Completeness, Spec §FR-001] (right, rechecks/round3-boxes-l.md: FR-001 names all three reads)
- [x] CHK002 - Does the spec state the result for each store state: missing, existence check failing, unopenable for a while, unopenable for the whole wait, damaged? [Completeness, Spec §FR-001..FR-003] (right, rechecks/round3-boxes-l.md: missing and damaged FR-003; existence check Clarifications 2; for a while FR-001; whole wait FR-002)
- [x] CHK003 - Does the spec answer whether a recorded consent could ever have been lost, with the reason? [Completeness, Spec §AC-4 section] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: the AC-4 section names both older cases and the withdrawal, with the reason, and FR-004 points to it; first reading wrong: two older cases were denied)

## Requirement Clarity

- [x] CHK004 - Is the wait bounded by a named value (the store's lock wait and lock step) rather than "a moment" or "a while"? [Clarity, Spec §FR-001, Key Entities] (right, rechecks/round3-boxes-l.md: FR-001 "up to the store's lock wait and at its lock step"; Key Entities)
- [x] CHK005 - Is "cannot be opened" told apart from "cannot be read" and "damaged" clearly enough that only one is retried? [Clarity, Spec §Clarifications, FR-003] (right, rechecks/round3-boxes-l.md: Clarifications 2, Edge Cases 1, FR-003)

## Requirement Consistency

- [x] CHK006 - Do FR-002 and SC-003 give the same code and text for a store that stays unopenable? [Consistency, Spec §FR-002, SC-003] (right, rechecks/round3-boxes-l.md: the same code in both; the text stands in FR-002 and US2-AC1, SC-003 names only the code)
- [x] CHK007 - Does "no new command, option, message or stored field" (FR-005) agree with the unchanged refusal texts in FR-002 and FR-003? [Consistency] (right, rechecks/round3-boxes-l.md: FR-005; FR-002 and FR-003 keep today's refusals)

## Acceptance Criteria Quality

- [x] CHK008 - Is the many-writers run specified with its size (12 rounds of 8 programs) and the before/after counts? [Measurability, Spec §SC-001] (right, rechecks/round3-boxes-l.md: SC-001, 0 of 96 against 3 of 96)
- [x] CHK009 - Is the planted fault (a single attempt) named, together with the check that must catch it? [Measurability, Spec §SC-002, Edge Cases] (right, rechecks/round3-boxes-l.md: SC-002, Edge Cases 2)

## Scenario and Edge Case Coverage

- [x] CHK010 - Does the spec say what happens on Linux and macOS, where the unopenable moment does not occur? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 4)
- [x] CHK011 - Is the case covered where the retry would turn a real fault into consent, and is it forbidden? [Coverage, Spec §FR-002, User Story 2] (right, rechecks/round3-boxes-l.md: FR-002 "MUST never count as consent"; US2)
- [x] CHK012 - Is the behaviour of writes stated as unchanged (lock, read, change, replace)? [Coverage, Spec §FR-004] (right, rechecks/round3-boxes-l.md: FR-004)

## Dependencies and Assumptions

- [x] CHK013 - Is the assumption that the lock wait outlasts a replace stated and justified? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-l.md: Assumptions 1, with its reason)
- [x] CHK014 - Are the predecessor checks (r6_consent_single_store's concurrent mode, the first-refusal printout) named as dependencies? [Dependency, Spec §Dependencies] (right, rechecks/round3-boxes-l.md: Dependencies, both)

## Notes

- Author's notes (not ticks):
  - CHK001: covered by the Clarifications answer and FR-001.
  - CHK010: a skip line is planned (plan, Structure Decision).
  - CHK009: the planted fault can't be switched on from the test. It is planted by a one-attempt build (quickstart step 4).
