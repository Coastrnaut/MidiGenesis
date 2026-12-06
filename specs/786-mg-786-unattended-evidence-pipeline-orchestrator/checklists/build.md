# Build Requirements Quality Checklist: Unattended evidence pipeline orchestrator

**Purpose**: Requirements-quality gate (domain set: build) for MG-786 before tasks and implement
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (out of scope per P2)

Note: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Does every user story carry Given/When/Then acceptance scenarios, including negative cases (missing, duplicate, stale entry; failed runner; malformed registry)? [Completeness, Spec §User Scenarios]
- [x] CHK002 Are all per-entry statuses and their meaning defined so no registered entry can end without one? [Completeness, Spec §FR-006, US3]
- [x] CHK003 Are the reuse-key fields listed completely and is binary sha256 explicitly excluded? [Completeness, Spec §FR-005]
- [x] CHK004 Is the behaviour before the evidence build exists (MG-769 pending) specified? [Completeness, Spec §Edge Cases]
- [x] CHK005 Are song-keeping requirements for entries that produce songs stated (folder, index sha256, never the MIDI bytes)? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 Is "deterministic order" defined precisely (dependency order with ties broken by entry id)? [Clarity, Spec §FR-003]
- [x] CHK007 Is "byte-identical plan" free of time- and path-dependent content by requirement? [Clarity, Spec §FR-003, FR-008]
- [x] CHK008 Are the terms reused, ran, not_run, failed, blocked_by and entry_hash_mismatch defined consistently between spec and data model? [Clarity, Spec §Key Entities]
- [x] CHK009 Is the matching rule for the driving-commit component of the reuse key stated without ambiguity? [Clarity, Plan §Assumptions]

## Requirement Consistency

- [x] CHK010 Do the five Clarifications answers agree with the functional requirements and the plan Assumptions (Python, no paid arms, --jobs max 4, run id, offline)? [Consistency, Spec §Clarifications]
- [x] CHK011 Is the outcome precedence (selfcheck_failed > entry_hash_mismatch > run_failed > complete) consistent between spec, plan and contract? [Consistency, Plan §Order and decisions]
- [x] CHK012 Do the edge cases agree with the contract's exit table (no binaries -> 2, non-empty --out -> 3)? [Consistency, Spec §Edge Cases, Contract]

## Error and Exit-Code Semantics

- [x] CHK013 Are exit codes limited to the R6-061 classes (0, 2, 3, 5) with every verdict carried in `outcome` and no new code? [Consistency, Spec §FR-007]
- [x] CHK014 Is each non-zero exit mapped to a concrete tool failure (usage, io, validation) rather than a verdict? [Clarity, Contract]

## Traceability

- [x] CHK015 Does every acceptance scenario map to one of the four named tests? [Traceability, Spec §Independent Test]
- [x] CHK016 Is the evidence file for the pass run named (.autonomy/evidence/MG-786/pipeline-dry-run.json) and the golden plan deliverable named? [Traceability, Spec §Divergence note, Plan §Files]
- [x] CHK017 Are the success criteria each traceable to a test or evidence item? [Traceability, Spec §Success Criteria]

## Constraints

- [x] CHK018 Are the Qt-free core, offline default (zero outbound connections, 0 USD) and `python -I` requirements stated? [Constraints, Spec §FR-011]
- [x] CHK019 Are privacy requirements for the summary and plan stated (no credentials, no home-directory path, no prompt or reply text)? [Constraints, Gap]
- [x] CHK020 Is it stated that optional-extension arms (paid, live-local) are never registry content and never started? [Constraints, Spec §FR-004]

## Notes

- Reviewed per preamble S4.1; unmet items are fixed in spec or plan before ticking.
