# Requirements Quality Checklist: catalogue ranges and evidence (MG-3712)

**Purpose**: Unit tests for the MG-3712 requirements (ranges, provenance, equivalence evidence)
**Created**: 2026-12-18
**Ownership**: `[x]` means the reviewer judged the requirement quality met.

## Completeness

- [x] CHK001 - Are all uncatalogued GM guitar and bass programs listed by number? [Completeness, Spec §FR-001]
- [x] CHK002 - Is each new range given as numbers and note names with its source? [Completeness, Spec §FR-002, research.md]
- [x] CHK003 - Is the polyphony of the new entries defined? [Completeness, Spec §FR-010]

## Clarity

- [x] CHK004 - Is the program numbering base stated? [Clarity, Clarifications, Edge Cases]
- [x] CHK005 - Are the gate-text requirements specific (instrument name, range, PROGRAM source)? [Clarity, Spec §FR-004, US1]

## Consistency

- [x] CHK006 - Do the PROGRAM 34 and 30 ranges agree across spec, research and plan? [Consistency, Spec §FR-003]
- [x] CHK007 - Is "existing entries unchanged" consistent with the planned test edit of the MG-618 uncatalogued example? [Consistency, Spec §FR-005, §FR-007, plan]

## Evidence & provenance

- [x] CHK008 - Is it stated that no range is tuned to songs, Lakh files or funk titles? [Provenance, Spec §FR-002]
- [x] CHK009 - Are the equivalence inputs, both binaries and the committed result form defined? [Measurability, Spec §FR-006, plan]
- [x] CHK010 - Is it stated that private songs and tables stay outside the repository? [Privacy, Spec §FR-006]
- [x] CHK011 - Is the fix35 report limited to a count? [Clarity, Spec §SC-004]

## Scope

- [x] CHK012 - Is the generation boundary (no new mutation or editor choices) defined? [Scope, Spec §FR-009]
- [x] CHK013 - Are tuning and opened-synth-bass precedence cases addressed? [Edge Case]
- [x] CHK014 - Is the Qt-free constraint stated? [Constraint, Spec §FR-008]
