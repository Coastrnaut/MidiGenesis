# Requirements Quality Checklist: catalogue ranges and evidence (MG-3712)

**Purpose**: Unit tests for the MG-3712 requirements (ranges, provenance, equivalence evidence)
**Created**: 2026-12-18
**Ownership**: `[x]` means the reviewer judged the requirement quality met.

## Completeness

- [ ] CHK001 - Are all uncatalogued GM guitar and bass programs listed by number? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is each new range given as numbers and note names with its source? [Completeness, Spec §FR-002, research.md]
- [ ] CHK003 - Is the polyphony of the new entries defined? [Completeness, Spec §FR-010]

## Clarity

- [ ] CHK004 - Is the program numbering base stated? [Clarity, Clarifications, Edge Cases]
- [ ] CHK005 - Are the gate-text requirements specific (instrument name, range, PROGRAM source)? [Clarity, Spec §FR-004, US1]

## Consistency

- [ ] CHK006 - Do the PROGRAM 34 and 30 ranges agree across spec, research and plan? [Consistency, Spec §FR-003]
- [ ] CHK007 - Is "existing entries unchanged" consistent with the planned test edit of the MG-618 uncatalogued example? [Consistency, Spec §FR-005, §FR-007, plan]

## Evidence & provenance

- [ ] CHK008 - Is it stated that no range is tuned to songs, Lakh files or funk titles? [Provenance, Spec §FR-002]
- [ ] CHK009 - Are the equivalence inputs, both binaries and the committed result form defined? [Measurability, Spec §FR-006, plan]
- [ ] CHK010 - Is it stated that private songs and tables stay outside the repository? [Privacy, Spec §FR-006]
- [ ] CHK011 - Is the fix35 report limited to a count? [Clarity, Spec §SC-004]

## Scope

- [ ] CHK012 - Is the generation boundary (no new mutation or editor choices) defined? [Scope, Spec §FR-009]
- [ ] CHK013 - Are tuning and opened-synth-bass precedence cases addressed? [Edge Case]
- [ ] CHK014 - Is the Qt-free constraint stated? [Constraint, Spec §FR-008]
