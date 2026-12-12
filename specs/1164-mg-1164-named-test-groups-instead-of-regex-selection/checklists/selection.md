# Test Selection Requirements Checklist: named test groups

**Purpose**: Unit tests for the requirements of MG-1164 (group names, same-set proof, gate selection, check scope and exceptions, docs and CLAUDE.md draft, planted cases)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [x] CHK001 - Does FR-003's "no pattern characters" name the allowed characters as a plain list? [Clarity, Spec §FR-003]
- [x] CHK002 - Is the macOS core job's `-E` name pattern and `grep -vE` listing named in FR-006 as places to change? [Completeness, Spec §FR-006]
- [x] CHK003 - Is a "pattern argument" of `-R`/`-E` defined so the gate's tool-built exact-name exclusion is distinguishable? [Clarity, Spec §FR-007, §FR-008]
- [x] CHK004 - Is the `GATE_TEST_LIST` hand-off to ctest stated without requiring the gate to build a pattern from names? [Clarity, Spec §FR-015]

## Requirement Completeness

- [x] CHK005 - Is the CLAUDE.md draft wording present in the spec, as the owner rule requires the lead to confirm text before commit? [Gap, Spec §FR-010]
- [x] CHK006 - Are exit codes and a run-time bound of the check specified? [Gap, Non-Functional]
- [x] CHK007 - Is the location of the FR-011 reference doc named? [Gap, Spec §FR-011]
- [x] CHK008 - Are the affected presets for the before/after lists enumerated (or given by a rule)? [Completeness, Spec §FR-002, §FR-017]
- [x] CHK009 - Is the build tree the FR-014 label comparison reads named? [Gap, Spec §FR-014]

## Requirement Consistency

- [x] CHK010 - Do FR-012's planted kinds match SC-004's count (4 kinds plus containment)? [Consistency]
- [x] CHK011 - Is the CLAUDE.md research-section exclusion (line with the governance/docs pattern in "Research lead") consistent between FR-010, FR-016 and the Input? [Consistency]
- [x] CHK012 - Is FR-001's core Debug group consistent with B6 (agents never build core) and the evidence plan? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-005 ("one command with no pattern characters") be measured against the FR-003 character list? [Measurability, Spec §SC-005]
- [x] CHK014 - Is SC-003's row count fixed (12 plus the counted CLAUDE.md engineering lines)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the case of a test without a tier label covered by the same-set rule? [Coverage, Edge Cases]
- [x] CHK016 - Is CTest's substring label matching addressed so plain labels behave as exact names? [Coverage, Assumptions, Spec §FR-004]
- [x] CHK017 - Are dated records and research docs excluded from both edits and scan? [Coverage, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK018 - Is MG-1014's tier label presence stated as checked at this base? [Assumption]
- [x] CHK019 - Is MG-1087's amendment to use these groups named as follow-on, not as part of this delivery? [Dependency, Input]
