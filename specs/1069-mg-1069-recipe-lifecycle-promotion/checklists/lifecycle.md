# Lifecycle Requirements Checklist: Recipe lifecycle and promotion

**Purpose**: Requirements-quality review (unit tests for the English of spec, plan, data model and contracts) before tasks/analyze
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the criterion; it says nothing about the
implementation. Depth: standard; audience: reviewer at merge; focus: lifecycle table, decision rules, evidence
integrity through the kit, honesty labels and no universal score, retirement and no deletion, determinism and offline.

## Requirement Completeness

- [x] CHK001 Are every member of the lifecycle table and of an entry specified with type and allowed values? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Are the members of the decision record listed, including evidence, checks, pairs, callers, migration and the previous entry? [Completeness, Spec §FR-014, data-model]
- [x] CHK003 Is the closed status set and the closed grade set stated, with the derived (never stored) states named? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 Is every refusal code named in the spec or data model, with the condition that triggers it? [Completeness, data-model "Refusal codes"]
- [x] CHK005 Are the caller map and migration approval documents specified (members, bounds, ordering)? [Completeness, Spec §FR-009, §FR-012, data-model]
- [x] CHK006 Is the command surface (which command reads, which writes) defined for every user story? [Completeness, Spec §FR-015, contracts]

## Requirement Clarity

- [x] CHK007 Is "technical evidence" defined by concrete checks (file integrity, manifest match, role present, notes in range)? [Clarity, Spec §FR-003, §FR-008]
- [x] CHK008 Is "stale" defined by named inputs (document hash, strategy versions), with the build version explicitly excluded? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK009 Is a "pair" defined (key = seed; equal tempo and title; which side is old and which new)? [Clarity, Spec §FR-010]
- [x] CHK010 Are the fixed grade labels quoted verbatim so "not listening-validated" cannot drift? [Clarity, data-model]
- [x] CHK011 Is the use-case id grammar and the role subset rule stated? [Clarity, Spec Edge Cases]
- [x] CHK012 Is the order in which checks run (so one planted defect yields one code) specified? [Clarity, contracts/lifecycle-api.md]

## Requirement Consistency

- [x] CHK013 Do the transition table (data-model) and FR-011/FR-018 agree on demotion of a promoted entry with failing evidence? [Consistency, Spec §FR-011, §FR-018]
- [x] CHK014 Are exit codes consistent between FR-017, the kit contract (7 for path escape) and the status CLI contract? [Consistency, Spec §FR-017, contracts]
- [x] CHK015 Do the spec's "no shipped table" (Clarifications) and the status CLI contract agree on the output without `--table`? [Consistency, Spec §FR-015, contracts/recipes-status-cli.md]

## Acceptance Criteria Quality

- [x] CHK016 Is every R8F19 acceptance (AC02, AC04, AC05, AC06) mapped to at least one acceptance scenario and success criterion? [Traceability, Spec US1-US4, SC-001..SC-004]
- [x] CHK017 Can "no universal score" be objectively verified (named outputs with no score member; a score request refused)? [Measurability, Spec §FR-004, SC-001, SC-002]
- [x] CHK018 Is the planted-defect list of SC-002 complete with respect to the refusal codes a reviewer would rely on? [Measurability, Spec SC-002]

## Scenario and Edge Case Coverage

- [x] CHK019 Are failure and recovery requirements defined for a decision interrupted after the record is written (orphan record, table unchanged)? [Recovery, Spec §FR-014]
- [x] CHK020 Is concurrent modification of the table addressed? [Edge Case, Spec §FR-014 table_changed]
- [x] CHK021 Are missing, malformed and duplicate-key tables addressed? [Edge Case, Spec Edge Cases]
- [x] CHK022 Are unknown recipe ids, empty evidence and index path escape addressed? [Edge Case, Spec Edge Cases]
- [x] CHK023 Is a request for the reserved `listening` grade addressed, and is the reason honest (no listening reader)? [Coverage, Spec §FR-003, Assumptions]

## Non-Functional Requirements

- [x] CHK024 Are offline and no-provider constraints stated for every command? [Security, Spec §FR-016]
- [x] CHK025 Is determinism defined including the inputs that would otherwise vary (clock, user name, absolute paths)? [Determinism, Spec §FR-016, §FR-018, research R7]
- [x] CHK026 Are privacy requirements stated for records (no machine identity, reviewer id only as given)? [Privacy, Spec Clarifications, plan Constitution Check]
- [x] CHK027 Are performance targets quantified? [Performance, Spec SC-006]
- [x] CHK028 Is the no-deletion rule stated for entries, records and recipe documents alike? [Safety, Spec §FR-013]

## Dependencies and Assumptions

- [x] CHK029 Are the MG-1044 run-folder rules relied on (index format, attempts terminal lines, path escape, no overwrite) named? [Dependency, Spec §FR-005, Assumptions]
- [x] CHK030 Is the assumption that evidence songs come from MG-1068 `recipes compose --manifest` stated, and the absence of a kit compose operation acknowledged? [Assumption, Spec Assumptions]

## Notes

- Review pass 1 (2026-12-10, autonomous reviewer): CHK009, CHK012-adjacent codes, CHK020 and CHK027 failed first and
  were fixed in the spec before ticking: pair sides and the `paired` grade rule (FR-010), `checks_failed` and
  `no_entry` named in FR-008/FR-018, `table_changed` (FR-014, data model), SC-006 performance targets.
- `/speckit-implement` reads checklist state but does not change markers.
