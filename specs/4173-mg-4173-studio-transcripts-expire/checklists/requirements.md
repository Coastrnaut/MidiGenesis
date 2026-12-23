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
- [ ] Requirements are testable and unambiguous. Reopened 2026-12-22 (reader a44, lead ruling 3): FR-002, FR-003 and FR-004 changed; FR-011..013 added.
  - Wrong in rechecks/round3-boxes-l.md (FR-001 against FR-012; the time of the no). The text is corrected 2026-12-23; a reader judges it again.
- [x] Success criteria are measurable. Reopened 2026-12-22 (reader a44, lead ruling 3): SC-005..007 added.
  - Right (rechecks/round3-boxes-l.md): SC-001 to SC-007 are counts or percentages.
- [x] Success criteria are technology-agnostic (no implementation details). Note: no tool or framework named.
- [ ] All acceptance scenarios are defined. Reopened 2026-12-22 (reader a44, lead ruling 3): US2-AC5 and AC6 changed or added; US4 and US5 added.
  - Wrong in rechecks/round3-boxes-l.md (US1-AC2 to AC4 without "confirmed"; the note's text in US3-AC1). The text is corrected 2026-12-23; a reader judges it again.
- [x] Edge cases are identified. Reopened 2026-12-22 (reader a44, lead rulings 3 and 4): new edge cases on 0, an open question of either kind, a damaged answer, entries not named in a no, and an unreadable time of the no.
  - Right (rechecks/round3-boxes-l.md): all listed. Not mentioned: a computer clock that is years ahead; the result follows from FR-001.
- [x] Scope is clearly bounded. Note: non-goals and the MG-180 vault exclusion are stated.
- [x] Dependencies and assumptions identified. Note: MG-179 predecessor; assumptions on end date, hourly check, 0.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria. Reopened 2026-12-22 (reader a44, lead ruling 3): FR-011..013 map to US4 and US5.
  - Right (rechecks/round3-boxes-l.md): FR-011 US5-AC1 and SC-005; FR-012 US4 and SC-007; FR-013 US5-AC3; FR-009 and FR-010 carry their own check.
- [x] User scenarios cover primary flows. Note: start, running, lowering, off, failure and foreign files.
- [ ] Feature meets measurable outcomes defined in Success Criteria. Note: SC-001..004 each tied to a story.
  - Opened again 2026-12-23 (lead decision): ticked too early (rechecks/round3-boxes-l.md); open until the log of the green run exists.
- [x] No implementation details leak into specification. Note: see the first item.

## Notes

- All items judged one by one on 2026-12-22 against spec.md; none needed a spec change.
- 2026-12-22: five items reopened after reader a44 and the lead's ruling 3 (this list was written already ticked).
