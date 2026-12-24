# Specification Quality Checklist: A consent counts only for the text the person saw (MG-4437)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No file, class or function in spec.md:1-119; "fingerprint" and "number of the text" are explained by use in :14-18.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :42: a yes counts for what the person read, not for what came later.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :12-18, :40 and :58 in plain words.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Both stories with reason, test and scenarios; all parts filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 and the edge case said a changed key asks again; the guide (privacy-security.md:330) and the code (ai_connection.cpp:1178, label "studio") say not; now "a changed key does not ask again today; that is MG-4337" (lead 2026-12-23); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A changed key asks no new question, the same in FR-001 (:84), edge case :73 and MG-4337; FR-002, FR-003 and FR-007 leave one reading. SC-004 is counted in the next box.
- [ ] Success criteria are measurable -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 270): repaired with its sentence (lead decision 5); open until a reader has seen the repair
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Sends, questions, texts and contacts only.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Other text US1-1, no trace US1-2, no US1-3, unchanged US1-4; watch US2-1, number raised US2-2, today US2-3.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :72-77: amount and song name, model, limit, key, unreadable yes, imported yes, note about the own server.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-009, :116-117 (no fingerprint for providers, the change of 2026-12-03 stays).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-4374, MG-1196, MG-4337 named; :114-118 say who is asked again and what a test can't stop.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 276): repaired with its sentence; open until a reader has seen the repair
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A person with an old yes; somebody who changes a text.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable: after gate 2; its tests are not in gate 1's log
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box.

## Notes

- The boxes are open: a reader who did not write the specification judges them.
