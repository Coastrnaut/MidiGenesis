# Build Requirements Quality Checklist: Registry-wide metric report engine and seed variance

**Purpose**: Unit tests for the requirements of MG-667 (R6-005) at the merge gate (domain set: build)
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (out of scope per preamble P2)
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that implementation is complete.

## Requirement Completeness

- [x] CHK001 - Does every user story behaviour (registry report, legacy rewiring, single-path rule, seed variance) have Given/When/Then acceptance scenarios? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are negative scenarios specified for every invalid input of `studio analyze seeds` (missing spec, bad N, wrong file type, unreadable file, failing plan)? [Completeness, Spec §US2 scenarios 6-7]
- [x] CHK003 - Are the fields of a metric entry and of a per-metric seed statistic row fully enumerated? [Completeness, Spec §FR-001, §FR-006, Key Entities]
- [x] CHK004 - Is the behaviour for a metric with exactly one known seed specified? [Edge Case, Spec §US2 scenario 5]
- [x] CHK005 - Is the behaviour for a metric unknown in all seeds and in some seeds specified? [Edge Case, Spec §US2 scenario 3]
- [x] CHK006 - Is the result schema of the new command documented in a contract the spec names? [Completeness, Spec §FR-008, Clarifications Q1]

## Requirement Clarity

- [x] CHK007 - Are the bootstrap parameters (seed, resamples, quantile type, level, statistic) stated as exact values? [Clarity, Spec §FR-006, Clarifications Q2]
- [x] CHK008 - Is "byte-identical across two runs" defined precisely, including which options make the whole envelope deterministic? [Clarity, Spec §US2 scenario 1]
- [x] CHK009 - Is "second registry-wide evaluation path" defined measurably (which host sources are scanned and what counts as a hit)? [Clarity, Spec §FR-005]
- [x] CHK010 - Is "generator spec" defined (accepted file types) and is the seed range stated? [Clarity, Spec §FR-008, Assumptions]
- [x] CHK011 - Is the SD definition (sample, n-1) stated? [Clarity, Spec §FR-006]
- [x] CHK012 - Are success criteria measurable with counts or byte comparisons rather than adjectives? [Measurability, Spec §SC-001..SC-005]

## Requirement Consistency

- [x] CHK013 - Do the requirements agree with the Clarifications (envelope format, bootstrap settings, no legacy alias, offline)? [Consistency, Spec §Clarifications, §FR-012, §FR-013]
- [x] CHK014 - Do the plan Assumptions (MGL-only spec, seeds 1..N, N <= 100, normalized value aggregated) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK015 - Is the statement that the legacy `midigenesis analyze` "stays unchanged" consistent with rewiring `--all` to the engine (output byte-identical)? [Consistency, Spec §FR-004]
- [x] CHK016 - Is the scope boundary with R6-069 (`studio analyze --all` not built here) stated consistently in spec and plan? [Consistency, Spec §Assumptions, Plan §Summary]

## Error and Exit-Code Semantics

- [x] CHK017 - Are all error outcomes mapped to existing R6-061 exit codes with named error codes, and is it stated that no new exit code is introduced? [Spec §FR-009, Contract §Errors]
- [x] CHK018 - Is it specified that an error yields no partial statistics? [Spec §US2 scenario 7, Contract §Errors]
- [x] CHK019 - Is it stated that statistical results are data in `result`, not verdicts that change the exit code? [Contract §Result, Spec §FR-008]

## Traceability

- [x] CHK020 - Does every acceptance scenario map to one of the named tests (`core.r6_registry_report`, `core.r6_seed_variance`, `cli.r6_studio_analyze_seeds`)? [Traceability, Spec §Independent Test, Plan §Tests]
- [x] CHK021 - Are the evidence files named (golden JSON, count log) and their location under `.autonomy/evidence/MG-667/` stated? [Traceability, Spec §Assumptions, Plan §Evidence]
- [x] CHK022 - Is the legacy byte-identity requirement backed by goldens captured before the change and named in the plan? [Traceability, Spec §SC-004, Plan §Tests]

## Constraints

- [x] CHK023 - Is the Qt-free, I/O-free core requirement for the engine stated? [Constraint, Plan §Constraints, Constitution II]
- [x] CHK024 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §FR-012]
- [x] CHK025 - Is it specified that output contains no personal path and no credentials (spec file name and sha256 only)? [Privacy, Spec §FR-011]
- [x] CHK026 - Is the "diagnostic, not quality" labelling requirement stated for every rendered result? [Constraint, Spec §FR-011, Constitution VI]

## Notes

- Items are evaluated in step 4.1 (checklist review) before `/speckit-tasks`.
