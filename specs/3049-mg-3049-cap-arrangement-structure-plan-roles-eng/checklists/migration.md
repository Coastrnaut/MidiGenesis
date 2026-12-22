# Migration Requirements Quality Checklist: MG-3049

**Purpose**: Requirements quality for migration fidelity, role and instrument preservation, planted rejection and
backward compatibility
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done.

## Migration fidelity

- [x] CHK001 - Is "migration" identified as one specific conversion, so the requirement cannot be read as another? [Clarity, Spec §Input terms, research R1]
- [x] CHK002 - Is "harmonic map" defined with its unit (one chord per bar, in order)? [Clarity, Spec §Input terms]
- [x] CHK003 - Is the comparison rule for chords (item-by-item text, counts equal) stated? [Measurability, Spec §Clarifications, contract]
- [x] CHK004 - Is the case of a section without a harmonic map specified (nothing invented)? [Edge Case, Spec §US1-2]
- [x] CHK005 - Is an unreadable harmonic map item specified as a refusal naming the item, never a silent drop? [Exception Flow, Spec §FR-004]
- [x] CHK006 - Are the chord forms covered (secondary dominant, borrowed, seventh, chord symbol) named? [Coverage, Spec §US1-1]

## Role and instrument preservation

- [x] CHK007 - Is "choir chord role" defined (chords role plus choir instrument)? [Clarity, Spec §Input terms]
- [x] CHK008 - Is the matching of plan track to migrated track defined when names change? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the expected program defined by reference to the instrument table rather than a literal? [Clarity, Spec §Clarifications, research R3]
- [x] CHK010 - Are multiple tracks of one role covered? [Coverage, Spec §US2-3]
- [x] CHK011 - Is the fate of the instruments_applied flag stated and justified? [Consistency, Spec §Clarifications]

## Planted rejection

- [x] CHK012 - Are all four planted losing runs named (dropped harmony, reordered harmony, dropped instrument, changed role)? [Completeness, Spec §US3, SC-003]
- [x] CHK013 - Is the required output of a rejection (section or track named, printed as caught) specified? [Measurability, Spec §US3, FR-006]
- [x] CHK014 - Do the guard rule and the planted runs use one shared rule, so the planted rejection proves the guard? [Consistency, plan Summary, contract]

## Backward compatibility and scope

- [x] CHK015 - Is "new plans only" stated with what stays unchanged (stored plans, stored MGL)? [Completeness, Spec §FR-005, Edge Cases]
- [x] CHK016 - Is a measurable criterion given for no regression (existing suites unchanged)? [Measurability, Spec §SC-004]
- [x] CHK017 - Is the limit on product changes (migration step only, no grammar file) documented? [Scope, Spec §Assumptions, plan]
- [x] CHK018 - Is the dependency on MG-3321's choir request path stated? [Dependency, Spec §Input terms, §US2]
- [x] CHK019 - Are offline and Qt-free constraints stated? [Non-Functional, plan Constitution Check]
- [x] CHK020 - Is it stated that no CLI command, MCP tool or schema literal is added? [Scope, Spec §Assumptions]
