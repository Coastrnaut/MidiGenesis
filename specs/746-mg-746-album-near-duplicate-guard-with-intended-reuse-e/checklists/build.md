# Build Requirements Quality Checklist: Album near-duplicate guard with intended-reuse exemption

**Purpose**: Merge-gate review of the MG-746 requirements (completeness, clarity, consistency, exit codes, traceability, constraints)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 Are the four planted near-copy kinds (transposed, re-rhythmed, re-voiced, section-transplanted) each given an acceptance scenario that names the expected pair and span? [Completeness, Spec §US1]
- [ ] CHK002 Is a negative Given/When/Then defined for an album without plants (no flag) and for a pair sharing only declared bible motifs (no flag)? [Completeness, Spec §US1-5, §US2-1]
- [ ] CHK003 Is what is masked (which notes of which occurrence) specified, including fragments and non-searchable motifs? [Completeness, Spec §FR-002, Plan §Design]
- [ ] CHK004 Are the report fields required on every flag (pair, kind, representation, n, unit, threshold, status, value, spans) listed? [Completeness, Spec §FR-004]
- [ ] CHK005 Are the outcomes of the CLI command enumerated, including the case of fewer than two song versions? [Completeness, Spec §FR-010, §US3-3]
- [ ] CHK006 Is the reference detector's place in the report and its exclusion from the verdict stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK007 Is "span" defined (declared sections, else consecutive 8-bar spans) with its label rule? [Clarity, Spec §Edge Cases, Plan §Design]
- [ ] CHK008 Is the span value defined unambiguously (which containment direction, maximum of both)? [Clarity, Spec §FR-003, Plan §Design]
- [ ] CHK009 Are threshold comparisons stated as inclusive and is the threshold status value named? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK010 Is the minimum span set size quantified and its reporting (too small, not flagged) defined? [Clarity, Spec §FR-006, Plan §Design]
- [ ] CHK011 Is the provisional-threshold derivation rule stated precisely enough to reproduce (grid, data, bound)? [Clarity, Plan §Design, Research §R4]

## Requirement Consistency

- [ ] CHK012 Do the Clarifications (provisional thresholds, R6-008 as reference, one library, offline) agree with FR-005, FR-007, FR-009 and FR-012? [Consistency, Spec §Clarifications]
- [ ] CHK013 Is the "no caller thresholds" rule consistent between spec FR-005, the plan API and the CLI parameter schema (album only)? [Consistency, Spec §FR-005, §FR-010]
- [ ] CHK014 Do plan Assumptions on fixtures (copies built in the test, R6-018 names as labels only) agree with the spec's acceptance scenarios? [Consistency, Plan §Assumptions]
- [ ] CHK015 Does the masking rule in the plan (voice-line notes inside the occurrence) match the spec's statement that declared reuse is not counted while the rest of a span still is? [Consistency, Spec §US2-3]

## Error and Exit-Code Semantics (R6-061)

- [ ] CHK016 Are the error codes and exits (ws.album.none 7, ws.album.token 2, other ws.album.* 5) and the Qt-free host refusal specified, with no new error code? [Completeness, Spec §FR-010, §US3-4, §US3-5]
- [ ] CHK017 Is the behaviour for an `unknown` comparison (empty set after masking) defined as neither flag nor zero? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria and Traceability

- [ ] CHK018 Is each success criterion measurable with a count or ratio (4 of 4, 0 flags, 100%, 0 bytes, < 60 s)? [Measurability, Spec §SC-001..SC-007]
- [ ] CHK019 Is each user story traced to a named test (core.r6_album_dup_guard, core.r6_album_dup_mask, cli.r6_album_duplicates) and is the ctest line given? [Traceability, Spec §US1-3, §FR-014]
- [ ] CHK020 Is the evidence location named (.autonomy/evidence/MG-746/)? [Traceability, Spec §FR-014]
- [ ] CHK021 Is the source check's forbidden vocabulary and file set specified so it can be judged objectively? [Measurability, Spec §FR-009, Plan §Design]

## Constraints (Qt-free core, offline, privacy)

- [ ] CHK022 Is the Qt-free placement of the analysis (mg_core, songs and note lists, no album types) stated? [Constraint, Spec §FR-012]
- [ ] CHK023 Are offline, no-network, no-process, write-nothing and no-personal-data rules stated? [Constraint, Spec §FR-012]
- [ ] CHK024 Is the wording rule (a similarity measurement, never an originality or copyright judgement) stated for every value and flag? [Constraint, Spec §FR-013]

## Notes

- Items are checked by the feature agent during the checklist review (preamble S4.1) and confirmed by the lead at merge.
