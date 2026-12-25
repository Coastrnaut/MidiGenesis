# Specification Quality Checklist: A damaged kept candidate is named and the rest stay usable

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Each item was judged on its own; the note names the section that meets it.


## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (reader W 2026-12-23: Assumptions named CandidateFlow::reload, CandidateStore and candidate_record.cpp; now "only the reading of the kept candidates, the tab and the new command change"; for the reader) -> wrong, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: Background named a source path and two line numbers; removed; open for a second look (right on second look, reader GG round 2, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md)
- [x] Focused on user value and business needs (met: Met: User Story 1 says why (one bad record hides all kept work).)
- [x] Written for non-technical stakeholders (met: Met: stories are in plain words (tab, apply, command line).)
- [x] All mandatory sections completed (met: Met: background, stories, edge cases, requirements, entities, success criteria and assumptions are all filled.)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (met: Met: no marker in spec.md.)
- [x] Requirements are testable and unambiguous (met: Met: each FR names an observable result (listed, named with number/code/words, not deleted, refused, exit 0).)
- [x] Success criteria are measurable (met: Met: SC-001..005 are counts (2 of 2, 1 of 1, 0, 0, each scenario).)
- [x] Success criteria are technology-agnostic (no implementation details) (met: Met: SC talks of candidates listed, named and applied, not of internals.)
- [x] All acceptance scenarios are defined (met: Met: US1 has 4 Given/When/Then scenarios, US2 has 3.)
- [x] Edge cases are identified (met: Met: six edge cases (all damaged, damaged parent, discarded, re-kept, store failure, old records).)
- [x] Scope is clearly bounded (met: Met: Assumptions exclude MCP and the child edit flow (MG-4145 AC-1/AC-2).)
- [x] Dependencies and assumptions identified (met: Met: Assumptions name the other agents' areas and slot 6's agreement.)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (reader ae11, 2026-12-23: wrong, FR-009 had no scenario; US2 scenario 4 added; open for a second look) (was: Met: FR-001..004 map to US1 scenarios 1-4, FR-005 to US1.3, FR-006 to US1.1, FR-007 to US2.1-3, FR-008/009 to edge cases and SC.) (gate 4c review 2026-12-25: second look: met, US2 scenario 4 (spec.md:71) proves FR-009 with a planted text that must appear in neither the tab nor the command)
- [x] User scenarios cover primary flows (met: Met: the tab and the command line, the two places the lead named.)
- [x] Feature meets measurable outcomes defined in Success Criteria (met: Met: SC-001..005 follow from FR-001..007.) -> reopened, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: converge.md says SC-005 is not met for the tab (no planted fault has made ac01_tab_names_damaged fail; T014 open) (gate 4c review 2026-12-25: second look: met, T014 ran: with planted-4186-old-stop.patch ac01_tab_names_damaged failed (spec-handover/g4-batches-plants-run-2026-12-24/B03-red.log), so SC-005 holds for the tab; the feature tests passed in gate 4c)
- [x] No implementation details leak into specification (reader W 2026-12-23: as above, the internal names are out of Assumptions; for the reader) -> wrong, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: as above; removed; open for a second look (right on second look, reader GG round 2, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md)

## Notes

- Product-facing names (commands, test names, diagnostic codes) are not implementation details.
