# Specification Quality Checklist: MG-4384 the MCP server refuses to write into a damaged song

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

Boxes stay open for the reader (the lead's rule); each line carries the author's judgement.

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) (author: the Background cites mcp_main.cpp:151-166 for the confirmed fault; requirements name only product-facing commands, tools and codes)
- [ ] Focused on user value and business needs (author: the person keeps the last intact versions and can still read the music out)
- [ ] Written for non-technical stakeholders (author: plain words; tool names are what an MCP client sees)
- [ ] All mandatory sections completed (author: stories, edge cases, FR, entity, SC, assumptions)

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain (author: none)
- [ ] Requirements are testable and unambiguous (author: each FR names a refusal code, a tool reply or a byte comparison)
- [ ] Success criteria are measurable (author: counts and a byte comparison)
- [ ] Success criteria are technology-agnostic (no implementation details) (author: SC speak of versions, refusals, replies and files)
- [ ] All acceptance scenarios are defined (author: US1 has 4, US2 has 3)
- [ ] Edge cases are identified (author: six: no grant, held song, check cannot run, damage during the run, MG-4050 history, low space)
- [ ] Scope is clearly bounded (author: Assumptions put MG-4049 and MG-4114 out; no new check or words)
- [ ] Dependencies and assumptions identified (author: MG-4050 for the history part)

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria (author: FR-001/002 to US1.1-3, FR-003 to the edge case "damage during the run", FR-004/005 to US2, FR-006 to SC-004, FR-007 to US2.3, FR-008 to SC-002 and the words compared)
- [ ] User scenarios cover primary flows (author: both grants, reading with and without a grant)
- [ ] Feature meets measurable outcomes defined in Success Criteria (author: SC-001..005 follow from FR-001..008)
- [ ] No implementation details leak into specification (author: as the first item)

## Notes

- Product-facing names (commands, MCP tool names, diagnostic codes, test names) are not implementation details.
