# Specification Quality Checklist: Connected assistants get nothing of a marked song (MG-4339)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No file, tool or class name in spec.md:1-85; "server", "tool" and "resource" are the words of the assistant's connection.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :26-28: from the mark on the assistant gets nothing of the song, and the person sees no window before each read.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :11-12, :26 and :41 explain both servers and the fixed line in plain words.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Both stories have reason, test and scenarios (:24-51).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 any mark or unreadable: refuse; FR-003 one sentence word for word; FR-004 settles a tool nobody has classed; order against other checks in FR-003 and :57.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): SC-001 100% of the running list and 0 answers with a canary word (the word is explained in MG-4303 :82-83); SC-002 the next call; SC-003 one tool left out.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Tools, answers and calls only.
- [x] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (the refused attempt with its real reason in the local record) had no scenario here or in MG-4303; US1 scenario 4 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-005 has US1-4 now (:37); FR-001: US1 1-2; FR-002: US2 1-3; FR-006: US1-3.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :55-57: marks unreadable, a tool that changes the song, an error of another check first.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :19-20 (which tools stay, no tool to set a mark), :84-85.
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :84 names what a mark can't stop and MG-4342 for the page; :12 MG-4303.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001: SC-001/002; FR-002: US2; FR-003: US2-2 and SC-001; FR-004: SC-003; FR-005: US1-4; FR-006: US1-3.
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A connected song, a mark set meanwhile, a folder of plan files, an open session.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log (gate 4c review 2026-12-25: second look: met, private.route.r12_song, r12_song_states and r12_files passed in gate 4c and each PF was seen red (T008))
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box.

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** docs/mcp/README.md and docs/guides/privacy-security.md; they change with MG-4342 in the same batch. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/mcp/README.md:215-229 says it
