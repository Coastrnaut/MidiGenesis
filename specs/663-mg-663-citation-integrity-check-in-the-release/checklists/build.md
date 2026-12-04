# Build Requirements Quality Checklist: Citation integrity check in the release

**Purpose**: Merge-gate review of the requirements quality of MG-663 (R6-086), build domain set
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)
**Audience/timing**: autonomous feature agent and the lead at merge; depth = merge gate; scope = this feature (P2 out of scope excluded)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Does every behaviour of the check (recount, cache hashes, identifier resolution, read-only, offline) have at least one Given/When/Then scenario? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are the negative cases of the failure line (counted link failing the rule, passing hash mismatch, network connection) each covered by a scenario? [Completeness, Spec §US1-AS1, §US2-AS2, §US4-AS1]
- [x] CHK003 - Are the use-verdict categories (counted, not_counted, partial, rejected, unreviewed, contrary) all defined? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the identifier statuses (ok, exempt, bib-gap, register-gap, missing) and which of them fail defined? [Completeness, Spec §FR-005]
- [x] CHK005 - Are the cache statuses (hash-verified, hash-mismatch, file absent, name-only, cache absent) and which of them fail defined? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK006 - Are the report's output files, location and the restriction on writing elsewhere specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is the counting rule stated with all four review conditions plus the access and once-per-reason conditions? [Clarity, Spec §FR-001]
- [x] CHK008 - Is "equals the sources.json summary" defined by the exact fields compared? [Clarity, Plan §Recount]
- [x] CHK009 - Is "cache absent" distinguished from a single missing file in an existing cache directory? [Clarity, Spec §US2-AS3, §US2-AS4]
- [x] CHK010 - Is the treatment of the brief's 366 versus the current recorded value unambiguous (informational, never decides the outcome)? [Clarity, Spec §SC-002, Plan §Command line]
- [x] CHK011 - Is the exemption for identifiers absent from the bibliography defined by a concrete register property rather than judgement? [Clarity, Spec §US3-AS2, §FR-005]
- [x] CHK012 - Are success criteria measurable (counts, 0 connection attempts, 0 changed bytes, time bound)? [Measurability, Spec §SC-001..SC-005]

## Requirement Consistency

- [x] CHK013 - Do the functional requirements agree with all five Clarifications (single-source rule, no builder run, offline resolution, line-by-line report, no provider)? [Consistency, Spec §Clarifications, §FR-001, §FR-007, §FR-009]
- [x] CHK014 - Do the spec's Assumptions agree with the plan's Assumptions (cache directory names, comparison target, exemptions)? [Consistency, Spec §Assumptions, Plan §Assumptions]
- [x] CHK015 - Is the acceptance wording "a manuscript DOI absent from the bibliography fails" consistent with the exemption rule (exemption only for register-marked compared systems or contrary/partial works)? [Consistency, Spec §FR-005, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK016 - Are exit codes limited to the R6-061 table (0, 1, 2, 3, 4) with no new code? [Consistency, Spec §FR-008, Contract §cli]
- [x] CHK017 - Is it stated that verdicts go in `result.outcome` and that a failing check still exits 0? [Clarity, Spec §FR-008]
- [x] CHK018 - Are the io and parse error conditions (which files, which malformations) enumerated? [Completeness, Spec §US4-AS3, Plan §Outcome and exit codes]

## Traceability

- [x] CHK019 - Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §User Stories, Plan §Test design]
- [x] CHK020 - Is the evidence location (`.autonomy/evidence/MG-663/` and the committed real-paper report) named? [Traceability, Plan §Files]
- [x] CHK021 - Is the golden report deliverable and its excluded run-specific fields defined? [Traceability, Spec §FR-010, Plan §Golden report]

## Constraints

- [x] CHK022 - Is the Qt-free core constraint addressed (no product code touched)? [Constraint, Spec §Assumptions, Plan §Constitution Check]
- [x] CHK023 - Is the offline default stated as zero outbound connections with a defined way to detect violations? [Constraint, Spec §FR-007, §SC-003]
- [x] CHK024 - Is the read-only boundary for docs/lab/paper/ stated together with how a violation is detected? [Constraint, Spec §FR-006, §US4-AS2]
- [x] CHK025 - Are privacy and credential rules covered (no credentials read, report holds only paths, hashes, identifiers)? [Constraint, Plan §Constitution Check VII]
- [x] CHK026 - Is `python -I` and standard-library-only stated for the check? [Constraint, Spec §Assumptions]

## Edge Cases

- [x] CHK027 - Are review override order, duplicate links within a reason, orphan reviews and DOI normalisation addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK028 - Is behaviour defined for a cache file path that points outside the cache directory? [Edge Case, Gap]
- [x] CHK029 - Is behaviour defined for an empty manuscript or one without identifiers? [Edge Case, Spec §Edge Cases]

## Notes

- Generated by /speckit-checklist (build domain set, preamble S4); reviewed in step 4.1.
