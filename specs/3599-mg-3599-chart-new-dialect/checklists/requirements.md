# Specification Quality Checklist: declared chords in a new MG Chart dialect version (MG-3599)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-15
**Feature**: [spec.md](../spec.md)

Each item was checked against spec.md, plan.md and tasks.md as they stand.

## Content Quality

- [x] No implementation details (languages, frameworks, APIs). The spec names chart statements (`CHART 2`, `CHORDS`),
  stable codes, lane codes, test names and fixture paths: these are product-facing names under CLAUDE.md. Functions and
  source files are named only in plan.md
- [x] Focused on user value and business needs (the composer declares harmony and sees bass fit; the 400 songs stay
  frozen)
- [x] Written for non-technical stakeholders (the Terms section explains dialect version, declared chord, chord tone,
  strong beat, bass lanes, chord fit and byte-identical)
- [x] All mandatory sections completed (stories with Given/When/Then, edge cases, FR-001..016, key entities,
  SC-001..006, assumptions, dependencies)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (the open choices are lead defaults in Assumptions)
- [x] Requirements are testable and unambiguous (each FR maps to a story scenario or SC; tasks.md names the test)
- [x] Success criteria are measurable (counts, hashes, byte equality, 5 of 5)
- [x] Success criteria are technology-agnostic (hashes and per-song tables, no framework or code names)
- [x] All acceptance scenarios are defined (4 stories, 13 scenarios)
- [x] Edge cases are identified (version line position and unknown version, slash chords, metre changes, looseness,
  non-bass lanes, many misses, caller cannot force a version)
- [x] Scope is clearly bounded (Assumptions lists what is out: harmony gates, chord suggestions or generation, MIDI chord
  data, any version-1 change, non-bass lanes)
- [x] Dependencies and assumptions identified (MG-3570..3574, MG-3593..3598, chord-symbol reader, strong-beat rule)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (FR-001..008 via stories 1-3 and SC-001..004; FR-009..013
  via story 4 and SC-006; FR-014 via SC-001 and SC-005; FR-015..016 via the existing catalog, census and Qt-free guards
  named in tasks.md)
- [x] User scenarios cover primary flows (declare, observe, stay frozen, travel through F2/F3/F5/F6/F8)
- [x] Feature meets measurable outcomes defined in Success Criteria (each SC has a task in tasks.md; nothing is built yet,
  so none is claimed met)
- [x] No implementation details leak into specification

## Notes

- Lead defaults recorded under the standing rule (reversible): the version is declared in the text (`CHART 2`), one chord
  per `CHORDS` line, the "sequencer" is the industrial `SEQ` lane, funk's bass lanes are `BASS` and `SYNB`.
- Spec only: no implementation until the lead schedules MG-3599 after F2 and F3 are on main.
