# Specification Quality Checklist: No AI request with a marked song (MG-4338)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No file, class or function in spec.md:1-102; routes are named by the numbers of MG-4303, which :11 links.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :26: whatever AI feature is started with a marked song, nothing is sent and the person reads why.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 and US2 open with a plain sentence (:26, :41), US3 is told by its title and :56; feature names are those of the window.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Three stories, each with priority, reason, test and scenarios; requirements, criteria, assumptions filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None; four questions answered (:17-20).
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): R3-R5 "goes out as before" against "refused" in MG-4303; repaired as CHK001; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): R3 to R5 have one end state now in :19, US1-4 and FR-004, the same as MG-4303 :238-241; FR-003 lists the four refusals; FR-005 says what "nothing was sent" means. The gaps in R10 and SC-001 are counted in privacy CHK001.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :93-96: 0 requests, every value of the list, 100% of the compared texts, each planted fault.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Requests, places that can send and texts; no code name.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004: US1-1 and US1-4; FR-006: US2 1-3; wrong song: US2-4; FR-005: US3-1; FR-007: US1 2-3.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :66-69: song gone, marks unreadable, no statement, answers from before the mark.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :100-102 (marks MG-4303, servers MG-4339, published together), "stage 1" at each place.
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :100-102, with the limit of Claude Code inside one started request.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/003: SC-002; FR-002: US2 1-4; FR-004: US1 1 and 4; FR-005: US3-1; FR-006: US2; FR-007: SC-003; FR-008: US1-1.
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Start with a marked song, mark set while waiting, refusal without cost.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; "statement of content" and "present marks" are explained at :86-87.

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** docs/guides/privacy-security.md and docs/guides/ai-composer.md; they change with MG-4342 in the same batch. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/guides/privacy-security.md:180-216 and ai-composer.md:1201-1203 say it
