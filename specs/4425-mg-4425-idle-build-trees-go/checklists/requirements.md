# Specification Quality Checklist: Build output of finished or idle work folders goes with one command

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The feature is a command for the lead; the names in :11 and :40 are the request's words and a file the person meets in the list. No function or script file in the requirements.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :12-13: a manual clean-up of the whole disk was needed; about 25 folders of 16 to 20 GB.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The reader is the lead; work folder, build tree and protected name are explained in :15-21, each story opens with a plain sentence.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 216): repaired with its sentence -> yes, independent reader, 2026-12-30 (C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d): US2 and US3 have their "Why this priority" now

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None; five questions answered.
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the protected names inside a tree were ambiguous ("gate" would stay by the spec, the script removes it); repaired as CHK002; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004 gives both ways with times and what "used" means, FR-005 the folder without a branch, FR-008 a token without a record, FR-010 the one name that counts inside a tree; US3-6 "an entry with a protected name" is settled by :20-21.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :157-162: 100% of the planted cases, one planted case for each rule, list and removal agree.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Trees, files, one command.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/002: US1; FR-003: US2-1; FR-004/005: US1 1-4; FR-006 to FR-012: US3 1-8; FR-013: US2-3; FR-014: edge case :109.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :107-113, seven cases, with half-removed trees in US2-2.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-012 (no source, branch or work folder), :170-171.
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :166-173, MG-4426, the build token (FR-008).
- [x] Which public page names this behaviour, and does it change with this feature? -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/guides/build.md:417-428 says it

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 225): repaired with its sentence -> yes, independent reader, 2026-12-30 (C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d): FR-015 has SC-005 now, the others have scenarios or edge cases
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Read the list, delete, what always stays.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; governance.r6_agent_slot_builds not in gate 1's log; ticked 2026-12-31 under ruling 592: the 28 rules' code is unchanged since 7798170490 (5e056702ff only adds), SC-001, 003, 004 shown by linux-ci 52946003357 governance.r6_agent_slot_builds no. 3519 and governance.build_token no. 3523 Passed; no gate shows these tests (C:/GIT/MidiGenesis-tmp/closeout/reads-low-6.fixed-705ae3b724.md, sha256 705ae3b724, independent reader, part 1 MG-4425 requirements:30, read at 04fea56c46)
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; FR-001 to FR-015 speak of folders, trees, tokens.

## Notes

- Boxes stay open: a reader who did not write the spec judges them (resume-2100.md, Checklists).
