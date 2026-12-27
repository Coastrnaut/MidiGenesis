# Specification Quality Checklist: MG-4384 the MCP server refuses to write into a damaged song

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

Boxes stay open for the reader (the lead's rule); each line carries the author's judgement.

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (author: the Background cites mcp_main.cpp:151-166 for the confirmed fault; requirements name only product-facing commands, tools and codes) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Focused on user value and business needs (author: the person keeps the last intact versions and can still read the music out) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Written for non-technical stakeholders (author: plain words; tool names are what an MCP client sees) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] All mandatory sections completed (author: stories, edge cases, FR, entity, SC, assumptions) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (author: none) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Requirements are testable and unambiguous (author: each FR names a refusal code, a tool reply or a byte comparison) -> wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US2 sc. 2 wants song.export of an intact version to answer "as it does without the grant", SC-003 "4 of 4 reading tools answer". The test has no approved candidate: export is only shown to give its own refusal (mcp_damag -> second look, reader GG F6 at cb20c0ca80, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: SC-003 right; US2 sc. 2 still says song.export of an intact version answers as without the grant (for a21f) -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): US2 sc. 2 says read and history answer as without the grant and song.export is not refused by the damage check, as SC-003 and mcp_damaged_song_test.cpp:324-331; every FR names a code, a reply or a byte comparison
- [x] Success criteria are measurable (author: counts and a byte comparison) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Success criteria are technology-agnostic (no implementation details) (author: SC speak of versions, refusals, replies and files) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] All acceptance scenarios are defined (author: US1 has 4, US2 has 3) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Edge cases are identified (author: six: no grant, held song, check cannot run, damage during the run, MG-4050 history, low space) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Scope is clearly bounded (author: Assumptions put MG-4049 and MG-4114 out; no new check or words) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Dependencies and assumptions identified (author: MG-4050 for the history part) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (author: FR-001/002 to US1.1-3, FR-003 to the edge case "damage during the run", FR-004/005 to US2, FR-006 to SC-004, FR-007 to US2.3, FR-008 to SC-002 and the words compared) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] User scenarios cover primary flows (author: both grants, reading with and without a grant) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [ ] Feature meets measurable outcomes defined in Success Criteria (author: SC-001..005 follow from FR-001..008) -> wrong as R06, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-003 (4 of 4 reading tools) not shown for export, the fixture has no approved candidate -> undecidable, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): SC-001..004 shown (#738-740); SC-005 needs the three planted runs (T008, T012, T014), not logged
- [x] No implementation details leak into specification (author: as the first item) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md

## Notes

- Product-facing names (commands, MCP tool names, diagnostic codes, test names) are not implementation details.
