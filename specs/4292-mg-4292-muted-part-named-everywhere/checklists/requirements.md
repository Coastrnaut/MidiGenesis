# Specification Quality Checklist: Every export names the muted parts it writes

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md names commands, fields and window texts only; the code places stand in research.md.
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:16-18 and 47: a part plays in the file although it is muted, and nothing says so.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The four stories (spec.md:41-118) are in the words of a person who exports.
- [x] All mandatory sections completed -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US3 lacked "Why this priority", US4 that and an Independent Test; added as SS wrote them; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 308): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 to FR-008 (spec.md:141-155) fix place, words and what stays; the paths are listed by name in SC-001.
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:167-176: one line for each of 22 paths (I counted 22), 0 differing bytes.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Paths, lines and bytes only (spec.md:167-176).
- [x] All acceptance scenarios are defined -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Each story's scenarios have a result and the no-muted-part case (spec.md:53-62, 76-86, 97-101, 112-118).
- [x] Edge cases are identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:122-135, 11 cases, the split export and the dry run included.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:125-132 and 180-183.
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:178-183; MG-4195 is named as the source of the words.
- [x] Which public page names this behaviour, and does it change with this feature? -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): research.md R6 names them, and they say it: docs/guides/professional.md:270-273, docs/cli/README.md:2773-2777, 3244-3246, 4808 and 4961, docs/mcp/README.md:1013-1014 and 1165-1166.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 US1, FR-003 US2 and US3, FR-004 US2/1, FR-005 US3/2, FR-006 US3/1, FR-007 US1/4 and US3/3, FR-008 US2/3.
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Window, commands, assistant, the rest (spec.md:41-118).
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): four of five tests passed in gate 1; backlog.mg_4292.ws_album_export (US2 AC4) not in the log, so 1 of the 22 paths of SC-001 has no run (gate 4c review 2026-12-25: second look: met, backlog.mg_4292.ws_album_export (US2 AC4) now passed in gate 4c with cli.mg4292.muted_part, core.mg4292.muted_part_studio, mcp.mg4292.muted_part and the mg4195 tests)
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): As the first box.

## Notes

- Boxes stay open: a reader who did not write the spec judges them (resume-2100.md, Checklists).
- Product-facing names (commands, MCP tools, the `muted_parts` field) are not implementation details (CLAUDE.md).
