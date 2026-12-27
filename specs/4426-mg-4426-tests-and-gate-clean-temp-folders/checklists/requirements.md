# Specification Quality Checklist: Tests and the gate clean up their temporary folders

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The subject is the tests themselves: test runners, tests by name (:113, FR-015) and settings (`MG_KEEP_TEMP`) are what the developer uses. Only :190 names a source file as an example; it can go with the repair of CHK018.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :11-13 and :52, :72: folders of killed tests filled the disk.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The reader is the developer; test program, run folder and left-over are explained in :15-21, stories open with plain sentences.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Four stories, each with reason, test and scenarios; all other parts filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None; seven questions answered.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004 (who keeps a folder), FR-005 (name and owner note), FR-012 (an hour, held by no gate), FR-013/005 (a protected entry inside stays, the rest goes); FR-015 and FR-007 don't clash, since FR-007 speaks of test programs of the runners (:17).
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :179-185: same number of entries, none left after a kill and a rerun, one planted folder for each keeping rule.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Entries and folders only.
- [ ] All acceptance scenarios are defined -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 239): repaired with its sentence; open until a reader has seen the repair
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :126-133, eight cases, with the reused process number and two starts at once.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :191-193 and the clarifications :31-32, :40-41 (only test steps of a gate, only own left-overs). The list of tests outside it is counted in CHK018.
- [ ] Dependencies and assumptions identified -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 242): repaired with its sentence; open until a reader has seen the repair
- [x] Which public page names this behaviour, and does it change with this feature? -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/guides/build.md:629-634 says it

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 243): repaired with its sentence; open until a reader has seen the repair
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Normal end, killed run, gate, comparison tests.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; core.test_temp_root, governance.r6_gate_temp, governance.temp_leak_extended not in gate 1's log
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; FR-001 to FR-016 name no function or source file.

## Notes

- Boxes stay open: a reader who did not write the spec judges them (resume-2100.md, Checklists).
