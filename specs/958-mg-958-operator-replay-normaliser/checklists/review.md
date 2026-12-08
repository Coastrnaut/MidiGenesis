# Review Checklist: Operator replay and report (MG-958)

**Purpose**: Requirements-quality review of replay equivalence (row O4), the normaliser rules, the provider restriction, refusals, inputs 5.1, rule 5.3 and the OK-line rule
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Is the order of the replay phases (chain check, build check, scratch rebuild, child re-runs, rejections, report) specified? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all compared step fields listed, with which ones may be volatile-only? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all replay report fields named, including counts and identity_evidence? [Completeness, Spec §Key Entities]
- [ ] CHK004 Are the op report fields specified, including the case of a session that never ran the runner? [Completeness, Spec §FR-006, US2]
- [ ] CHK005 Are the records the replay appends to the session (version children, re-run children, replay verdict) named? [Completeness, Spec §Edge Cases, Clarifications]

## Normaliser Rules

- [ ] CHK006 Is the source of the volatile list and its version named, and is editing it excluded? [Clarity, Spec §FR-003, Assumptions]
- [ ] CHK007 Is the anchor matching rule (plain text, case-insensitive, both slash forms, longest first) stated in a requirement and not only in the Clarifications? [Consistency, Spec §FR-003, Clarifications]
- [ ] CHK008 Is the post-replacement slash rule for strings holding `{` stated in a requirement? [Gap, Spec §FR-003]
- [ ] CHK009 Is the meaning of presence-only files defined (existence compared, bytes not)? [Clarity, Spec §FR-002]

## Provider Restriction and Refusals

- [ ] CHK010 Are the allowed providers listed exactly, and is every other provider a refused step with a named code? [Clarity, Spec §FR-007]
- [ ] CHK011 Is the refusal code of a recorded child whose argv no longer fits its template named? [Gap, Spec §US1 scenario 4]
- [ ] CHK012 Are all whole-replay refusals listed with exit and code (unverified, fresh not empty, build mismatch, missing input)? [Completeness, Spec §Edge Cases]
- [ ] CHK013 Is it stated that a refused replay starts no child? [Clarity, Spec §US1 scenario 3, SC-003]
- [ ] CHK014 Are the rejection verdicts (identical, mismatch, withheld, no_argv, session_state) defined? [Completeness, Spec §FR-005, Edge Cases]

## Equivalence (row O4, inputs 5.1, rule 5.3)

- [ ] CHK015 Is the comparison method (each tool replays its own copy, byte compare of printed result, report and appended records) defined? [Clarity, Clarifications, Spec §FR-004]
- [ ] CHK016 Is the planted divergence defined precisely enough to name the expected record and field? [Measurability, Clarifications, Spec §SC-002]
- [ ] CHK017 Are the allowed inputs limited to 5.1 (dev sessions recorded by the test and planted copies), with registered mode, the holdout, its backup and the sealed briefs excluded? [Coverage, Spec §FR-008]
- [ ] CHK018 Does the path map declare which fields may differ as code identity (none)? [Traceability, Spec §FR-008, plan.md]

## Acceptance Criteria and OK Line

- [ ] CHK019 Is the OK-line rule (printed only on a passing outcome) stated, with a planted failing case required? [Measurability, Spec §FR-009]
- [ ] CHK020 Is each success criterion tied to a named test? [Traceability, Spec §SC-001..SC-004]

## Dependencies

- [ ] CHK021 Are the dependencies on MG-956 (templates, request checks) and MG-957 (session files) stated? [Dependency, Spec §Assumptions]
