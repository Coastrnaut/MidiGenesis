# Transactional Edit Tools Requirements Checklist: MG-194

**Purpose**: Reviewer-owned requirements-quality review of atomic write and stale revision refusal, locks and safety boundaries
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all failure classes that must leave the session unchanged enumerated (bad op, lock, stale, full storage, malformed patch)? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK002 - Is the exact session state that "unchanged" covers (candidate set, revisions, open project) defined? [Clarity, Spec §SC-001]
- [x] CHK003 - Are the inputs and outputs of each of the four tools specified, including optional candidate targets? [Completeness, contracts/edit-tools.md]
- [x] CHK004 - Is the relation between preview output and apply output (same revision) stated as a requirement? [Completeness, Spec §SC-002]

## Requirement Clarity

- [x] CHK005 - Is "stale" defined precisely for both apply (base revision) and undo (expected revision)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is it unambiguous which preview refusals are data (`ok: false`) and which are tool errors? [Clarity, contracts rule 1]
- [x] CHK007 - Is the undo restored state (parent candidate or project) and its revision unambiguously defined? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Are the refusal codes consistent between spec clarifications, data model and contract? [Consistency]
- [x] CHK009 - Is the side-effect class of each tool consistent with "the user's project is never changed" (no project mutation capability)? [Consistency, Spec §FR-007]
- [x] CHK010 - Are lock invariants for parts, sections, chords and notes stated consistently with MG-159 behaviour? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are requirements defined for undo of a candidate with descendants and for unknown or foreign-session candidates? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are comparisons across different projects and comparisons of a state with itself covered? [Coverage, Spec §US4]
- [x] CHK013 - Are bounds for comparison lists (ids, plan locations) and the truncation signal specified? [Edge Case, Spec §Clarifications]

## Non-Functional and Safety

- [x] CHK014 - Is the absence of path, file, shell, network and process capability stated for every tool? [Security, Spec §FR-007]
- [x] CHK015 - Is the offline default preserved (no requirement implies any connection)? [Constraint, Constitution II/III]
- [x] CHK016 - Is the user-approval boundary (applying a candidate to the project stays a studio user action) explicit and testable? [Security, Spec §US1 AC4]
- [x] CHK017 - Are size limits for the patch input and the tool result stated? [Non-Functional, plan Technical Context]

## Dependencies, Evidence and Regression

- [x] CHK018 - Are dependencies on MG-159 transactions and MG-185 sessions documented as reused unchanged? [Dependency, Spec §Assumptions]
- [x] CHK019 - Is the evidence for the acceptance gate named (test names, red log, feature-check log)? [Traceability, plan Gate]
- [x] CHK020 - Is preservation of existing tools and goldens (only added entries change) stated as a requirement? [Regression, plan Migration]
- [x] CHK021 - Are no new third-party dependencies or license obligations introduced, and is that stated? [Dependency, Constitution VII]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked all-or-nothing edits with byte-compared session state on every refusal, export content returned in-band with no destination input and a scan proving no file writes, the default read-only permission policy with launch-time grants and denial before argument validation, and resources/prompts for both pinned revisions with escaped user data. Known deviations are documented (caching hints only on new methods; -32602 for unknown resources). At merge the audio describer was fixed for mono buffers and tiny sample rates (src/export), so the export tool's workaround is no longer required.
