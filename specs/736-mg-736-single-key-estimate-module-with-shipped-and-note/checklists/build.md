# Build Requirements Quality Checklist: Single key-estimate module (MG-736)

**Purpose**: Unit tests for the requirements of MG-736 (build domain set), reviewed before /speckit-analyze and at merge
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/key-estimate-api.md](../contracts/key-estimate-api.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the implementation is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 - Is the failure line of the prompt (notes_only changes with only the chord map; shipped differs from the existing estimate; a second key estimator added) covered by an explicit scenario each? [Completeness, Spec §US1-US3]
- [x] CHK003 - Are all options (mode, profile, match, input, bass_weight, final_root_boost) specified with values and defaults? [Completeness, Spec §FR-002..FR-008]
- [x] CHK004 - Are the metadata fields every result must carry listed by name? [Completeness, Spec §FR-009]
- [x] CHK005 - Is the equivalence set defined by concrete members and counts? [Completeness, Spec §FR-011]
- [x] CHK006 - Is the deliverable contract document and its required content named? [Completeness, Spec §FR-015]

## Requirement Clarity

- [x] CHK007 - Is "byte-identical"/"bit-for-bit" defined precisely enough to test (what is compared and at what representation)? [Clarity, Spec §FR-002, Plan §Assumptions A5]
- [x] CHK008 - Is "every existing golden" defined (which files and expectations)? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is "published profile values" clarified, including the verification status of each set? [Clarity, Spec §FR-004]
- [x] CHK010 - Are tie and undefined-input rules defined with a numeric tolerance and named reasons? [Clarity, Spec §Edge Cases]
- [x] CHK011 - Are the success criteria measurable with explicit counts or ratios? [Measurability, Spec §SC-001..SC-005]

## Requirement Consistency

- [x] CHK012 - Do the Clarifications (existing callers' modes, bass weight in notes_only) agree with FR-007 and FR-016? [Consistency, Spec §Clarifications]
- [x] CHK013 - Do spec and plan Assumptions agree on the profile sources and the `as` GAP? [Consistency, Spec §Assumptions, Plan §A1]
- [x] CHK014 - Are the documented deviations from the frozen theory definitions (bass weight default, reported key on sub-tolerance ties) stated consistently in spec, plan and contract? [Consistency, Plan §A2-A3]
- [x] CHK015 - Is the reported key for undefined input consistent between spec edge cases, plan design and data model? [Consistency]

## Error and Exit-Code Semantics

- [x] CHK016 - Are refusal conditions and named errors specified for invalid options, with no new process exit codes? [Completeness, Spec §FR-010]
- [x] CHK017 - Is it stated that undefined input is a flagged result, not an error? [Clarity, Spec §Edge Cases]

## Traceability

- [x] CHK018 - Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §US1-US3]
- [x] CHK019 - Are the evidence files (location, command, exit code, log sha256, revision) named? [Traceability, Spec §SC-005, Plan §Evidence]
- [x] CHK020 - Is the dependency on the in-progress predecessor and the merge base recorded in a divergence note? [Traceability, Spec §Divergence note]

## Constraints

- [x] CHK021 - Is the Qt-free core constraint stated for the module? [Constraint, Spec §FR-014]
- [x] CHK022 - Are offline default, zero network, 0 USD and no provider stated? [Constraint, Spec §FR-014, Clarifications]
- [x] CHK023 - Is it stated that no credentials or personal data appear in evidence or results? [Constraint, Gap]
- [x] CHK024 - Is it stated that no existing pin, golden or metric value may change and no pin is re-versioned? [Constraint, Spec §FR-013]
- [x] CHK025 - Is the independence rule toward the MG-728 reference (no reading of its sources or reading-decision notes; `check` CLI only, as an external test oracle) stated in spec and plan? [Constraint, Spec §FR-018, Plan §Test approach]

## Red-team fold-in (2026-12-05)

- [x] CHK026 - Is it specified which result fields keep today's values bit-for-bit and which callers read them, distinct from the D7 `key`? [Clarity, Spec §FR-002, FR-003, FR-016]
- [x] CHK027 - Is the dependence of `bass_weight` on how track roles are obtained (SMF program vs MGL role) and its consequence for ablations and reference comparisons stated? [Completeness, Spec §FR-007]
- [x] CHK028 - Is every red-team finding dispositioned (fixed, deferred with a spec line, or rejected with a reason)? [Traceability, redteam-dispositions.md, Spec §Deferred to MG-876]
- [x] CHK029 - Is the null-key behaviour of the adherence item that compares an estimate with a declared key specified? [Coverage, Spec §FR-019]

## Notes

- Generated by /speckit-checklist; reviewed in step 4.1 (preamble S4.1) before /speckit-tasks.
- Review 2026-12-05, fixes applied before ticking: CHK005 (FR-011/SC-001 counts 415 + 360 + 24 + 7 = 806), CHK012 (Q1 and FR-016 corrected: both existing call sites use notes only), CHK013 (spec assumption aligned with plan A1: no outbound verification of the as values), CHK014 (deviations added to the API contract), CHK015 (undefined key in data model), CHK016/CHK017 (FR-010: no new exit code, undefined is not an error), CHK018 (traceability table in spec), CHK019 (per-test evidence logs named), CHK023 (FR-017), CHK025 (FR-018 independence rule B5, lead 2026-12-05).
- Re-review after the red-team fold-in (2026-12-05): CHK001-CHK025 re-evaluated against the rewritten spec, plan, data model and contract (as dropped, D7 key with legacy fields, key null, FR-019, FR-020) and still met; CHK026-CHK029 met (FR-002/003/016, FR-007, redteam-dispositions.md, FR-019).
