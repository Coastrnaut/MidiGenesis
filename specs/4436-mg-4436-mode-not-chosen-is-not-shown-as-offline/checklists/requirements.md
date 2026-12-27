# Specification Quality Checklist: A network mode that was not chosen is not shown as Offline (MG-4436)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No file, class or function in spec.md:1-125; the table holds texts of the window.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :52: who reads "Offline" believes that nothing is sent, and does not choose it.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :13-15, :50, :71 in plain words; before and after stand side by side in the table.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Both stories with reason, test and scenarios; all parts filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [ ] Requirements are testable and unambiguous -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 252): repaired with its sentence (lead decision 4: the tooltips stay except those MG-4438 changes); open until a reader has seen the repair
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :113-116: 0 texts, 3 of 3 modes, 0 changes, 0 contacts.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Texts, modes and contacts only.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/007: US1-1; FR-002/003: US2; FR-004: US1-3; FR-005: US1-4, US2-1; FR-006: edge case :88 with its result.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :86-89: list closed without a pick, a second program, a mode that can't be read, the button to the setting.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-005 and :123-124 (which "Offline" texts stay).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-4104, MG-4110, MG-4379 with what each means here (:120-122).

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 259): repaired with its sentence; open until a reader has seen the repair
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A new user reads the list; the first pick, by mouse and keyboard, and after a restart.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box.

## Notes

- The boxes are open: a reader who did not write the specification judges them.
