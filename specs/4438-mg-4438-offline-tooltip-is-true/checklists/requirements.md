# Specification Quality Checklist: The tooltip of Offline says what is true (MG-4438)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 278): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :52-53, :67: here the person decides whether their music stays on this computer.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Both stories in plain words; the texts stand word for word in :22-32.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Both stories with reason, test and scenarios; all parts filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 and FR-006 point to texts given word for word; FR-002 forbids one sentence; FR-003 no change of behaviour.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :99-103: 2 of 2 tooltips, 0 sentences, 1 sentence. Note: SC-003 says "its two sentences", the page has four texts (:22-25, FR-006); it goes with the repair of the first box.
- [x] Success criteria are technology-agnostic (no implementation details) -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 286): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/002/004: US1 1-2; FR-006: US2 1-2; FR-003: SC-003.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :79-81: a batch started in the studio, after factory stop, the third mode without a tooltip.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :43-44 (a chosen provider's text stays), :108-110.
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-4331 as the source of the guides' words (:90, :111), the added tooltip of Local only (:107).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 291): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Choosing a mode, reading what is sent without a provider.
- [x] Feature meets measurable outcomes defined in Success Criteria -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-003 said 0 changed conditions, but privacy_summary.cpp:43-46 adds a case for no provider; SC-003 now names that condition (lead 2026-12-23: say which conditions change); open for a second look (reader tick02, 2026-12-24: right)
- [x] No implementation details leak into specification -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 279): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)

## Notes

- The boxes are open: a reader who did not write the specification judges them.
