# Specification Quality Checklist: Public texts say what is true (MG-4342)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: FR-003 now says "the unused library parts (listed in the plan)"; no code name is left. Earlier note:) -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 196): repaired with its sentence; open until a reader has seen the repair
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :24-26: the person knows before marking what is protected and what isn't.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 and both scenarios in plain words; only FR-003 speaks of code, counted above.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): One story with reason, test, scenarios; edge case, requirements, criteria, assumptions.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: FR-001 no longer asks for stage 2 limits and forbids them at once. Earlier note:) -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 demanded on every page the limits of MG-4303 FR-008 (stage 2) while forbidding to describe stage 2; FR-008 taken out of FR-001, the command line page links to it; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 202): repaired with its sentence; open until a reader has seen the repair
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :53-55: 100% of the table, every sentence with a test or a plain limit, the old sentence caught.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Pages, sentences and tests only.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001: US1 1-2; FR-002: US1-3; FR-004: SC-003 and the edge case.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :38: a page outside the table; the texts have no other states.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :17-18 (no stage 2, the unused parts stay), :45 (not the text of Claude Code).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-4303's table, MG-3941 for the unused parts. Note for MG-4303: its :458-459 still says these parts "go when the public texts change".

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001: SC-001/002; FR-002: US1-3; FR-003: the check of FR-004, test in the converge table; FR-004: SC-003.
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Reading the page before marking, looking for the limits, reading the settings.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log; the consent sentence is still to be built (a263)
- [x] No implementation details leak into specification (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: no code name is left in FR-003. Earlier note:) -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 197): repaired with its sentence; open until a reader has seen the repair

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** All pages in the table of its specification; that is the feature. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the pages of its table were opened: privacy-security.md:180-216, ai-composer.md:1201-1203, docs/mcp/README.md:215-229, docs/cli/README.md:3445-3472
