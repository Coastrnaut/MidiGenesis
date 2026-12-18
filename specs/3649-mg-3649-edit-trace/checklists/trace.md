# Requirements Quality Checklist: edit trace (MG-3649)

**Purpose**: Requirement quality for ids, pairing, revert/trim accounting, determinism, coverage counting and accept.py
hash safety
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met (reviewed by the feature agent under the
checklists-before-implement rule; fixes applied to the spec where an item failed).

## Requirement Completeness

- [x] CHK001 Are all four joined id schemes named with their exact source and null rule? [Completeness, Spec §FR-004]
- [x] CHK002 Is the directive op defined for every operation (morph strategy/policy/input_policy/changes, write, replace)? [Completeness, Spec §FR-002]
- [x] CHK003 Are all occurrence kinds listed, with the fields each carries? [Completeness, Spec §FR-003]
- [x] CHK004 Is the source of each revert and trim reason named (repitch_reverted, repitch_trims, omissions, strategy)? [Completeness, Spec §FR-006]
- [x] CHK005 Are counts of unchanged notes required, so that a silent drop is visible? [Completeness, Spec §FR-007a] (fixed: FR-007a added)

## Requirement Clarity

- [x] CHK006 Is the tick frame of before/after stated (absolute) and that of the scope index (extraction order)? [Clarity, Clarifications]
- [x] CHK007 Is the pairing order defined for writes (exact, register, pitch, onset move 1-2 ticks) and for morphs (input index)? [Clarity, Spec §FR-005]
- [x] CHK008 Is "occurrence id" defined without a new scheme? [Clarity, Spec §FR-004, research R1]

## Requirement Consistency

- [x] CHK009 Do FR-009, US3 and SC-004 agree on how trimmed and reverted occurrences count? [Consistency] (fixed: trimmed counts as changed, reverted never)
- [x] CHK010 Is the contract's coverage rule the same as FR-009? [Consistency, contracts/edit-trace.md] (fixed)
- [x] CHK011 Is directive ownership for policy changes beyond explicit changes stated once, without contradiction? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 Is each of the six planted kinds measurable with an expected kind and directive? [Measurability, Spec §SC-001, §FR-010]
- [x] CHK013 Is determinism measurable (byte-identical over two runs)? [Measurability, Spec §SC-003]
- [x] CHK014 Is id resolution measurable against the extraction, the trace and the `events` listing? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 Are straddling locked notes, duplicate notes, unresolved pairs, drum lanes, no-ops and untraced notes covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is a write into an empty lane (no before notes) covered: all occurrences added, scope_sha256 null? [Coverage, Spec §FR-001]
- [x] CHK017 Is chart-replace's per-scope trace with request indexes covered? [Coverage, Spec §US1 AS3]

## Non-Functional, Dependencies and Safety

- [x] CHK018 Is the Qt-free, offline core placement required? [Non-functional, Spec §FR-012]
- [x] CHK019 Is the accept.py rule-hash safety stated (review_evidence.py and accept.py unchanged)? [Dependency, Spec §FR-008, Assumptions]
- [x] CHK020 Are the predecessor features (MG-3645, MG-3647) and their fields named as assumptions? [Assumption, Spec §Assumptions]
- [x] CHK021 Is the MCP output-schema impact stated (one optional field, goldens refreshed)? [Dependency, Clarifications]
