# Specification Quality Checklist: Studio transcripts are deleted when their time is over

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs). Note: the file format named in FR-007 (version 1, session equal to the file name) is the product's on-disk contract, not an internal name; no class or function is named in requirements.
- [x] Focused on user value and business needs. Note: the promise "kept for N days" on screen and safe deletion.
- [x] Written for non-technical stakeholders. Note: stories use the studio's own words (retention, note, folder).
- [x] All mandatory sections completed. Note: stories, edge cases, FRs, entities, SCs, assumptions present.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain. Note: none written; defaults recorded in Assumptions.
- [x] Requirements are testable and unambiguous. Reopened 2026-12-22 (reader a44, lead ruling 3): FR-002, FR-003 and FR-004 changed; FR-011..013 added.
  - Right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: FR-001 "under a confirmed setting (FR-012)"; FR-012 gives the time of the no as the moment the entries were counted, and the code uses one time for the count, the stored no and the deletion (provider_studio.cpp). First reading wrong: FR-001 against FR-012; the time of the no.
- [x] Success criteria are measurable. Reopened 2026-12-22 (reader a44, lead ruling 3): SC-005..007 added.
  - Right (rechecks/round3-boxes-l.md): SC-001 to SC-007 are counts or percentages.
- [x] Success criteria are technology-agnostic (no implementation details). Note: no tool or framework named.
- [x] All acceptance scenarios are defined. Reopened 2026-12-22 (reader a44, lead ruling 3): US2-AC5 and AC6 changed or added; US4 and US5 added.
  - Right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: US1-AC1 to AC4 and SC-001 say "confirmed"; US3-AC1 and two edge cases use the one shared note text (transcripts.cpp:111). Small: US3-AC2 and AC3 quote the note with other punctuation or number than lines 112-113. First reading wrong: US1-AC2 to AC4 without "confirmed"; the note's text in US3-AC1.
- [x] Edge cases are identified. Reopened 2026-12-22 (reader a44, lead rulings 3 and 4): new edge cases on 0, an open question of either kind, a damaged answer, entries not named in a no, and an unreadable time of the no.
  - Right (rechecks/round3-boxes-l.md): all listed. Not mentioned: a computer clock that is years ahead; the result follows from FR-001.
- [x] Scope is clearly bounded. Note: non-goals and the MG-180 vault exclusion are stated.
- [x] Dependencies and assumptions identified. Note: MG-179 predecessor; assumptions on end date, hourly check, 0.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria. Reopened 2026-12-22 (reader a44, lead ruling 3): FR-011..013 map to US4 and US5.
  - Right (rechecks/round3-boxes-l.md): FR-011 US5-AC1 and SC-005; FR-012 US4 and SC-007; FR-013 US5-AC3; FR-009 and FR-010 carry their own check.
- [x] User scenarios cover primary flows. Note: start, running, lowering, off, failure and foreign files.
- [x] Feature meets measurable outcomes defined in Success Criteria (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md (reader EE at bba6e5b68f): test_provider_studio and test_privacy_payload passed at fd41692173 (batch-p-logs/r3-tests-rerun3-fd41692173.log; test_provider_studio failed in r3-tests-final.log); the gate must show test_provider_studio green again)
  - Opened again 2026-12-23 (lead decision): ticked too early (rechecks/round3-boxes-l.md); open until the log of the green run exists.
- [x] No implementation details leak into specification. Note: see the first item.

## Notes

- All items judged one by one on 2026-12-22 against spec.md; none needed a spec change.
- 2026-12-22: five items reopened after reader a44 and the lead's ruling 3 (this list was written already ticked).
