# Runner Checks Requirements Quality Checklist: mg_evidence preflight and result check

**Purpose**: Validate that the MG-915 requirements are complete, clear and testable before implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are all preflight steps named in order with their refusal codes? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the mode rule (registered vs dry) and which steps a dry run skips specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the compared build fields listed, and is the binary sha256 explicitly excluded? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the fallback path of the method gate (flag, allowed fallbacks, recorded deviation) defined? [Completeness, Spec §FR-004]
- [x] CHK005 - Are all result-validation rule families enumerated? [Completeness, Spec §FR-005]
- [x] CHK006 - Are the wording lint exits (clean, violation, unreadable) defined? [Completeness, Spec §FR-006]
- [x] CHK007 - Are deviation report schema, summary and `--write` behaviour specified? [Completeness, Spec §FR-007]
- [x] CHK008 - Is the evidence log named by path, with oracle outputs and path-map proposals? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK009 - Is the source of the clean-tree state (two read-only git queries) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is the source of cluster counts for the cluster-count gate defined, including when no step is recorded? [Clarity, Spec §FR-005]
- [x] CHK011 - Is the poller interval quantified (100 ms tables, 1 s bound sweep)? [Clarity, Spec §FR-008]
- [x] CHK012 - Is "the seven checks" mapped to the named steps? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK013 - Are preflight exit codes consistent between Clarifications, FR-001 and the contract? [Consistency, Spec §FR-001]
- [x] CHK014 - Do Key Entities match the data model (result check vs wording report split)? [Consistency, Spec §Key Entities]
- [x] CHK015 - Are poller exits stated in both the spec and the contract? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK016 - Are planted case counts given for preflight, result and deviation equivalence? [Measurability, Spec §SC-001..003]
- [x] CHK017 - Is the acceptance ctest regex stated exactly? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are missing or non-JSON inputs (frozen.json, validated_methods.json) handled as the oracle does? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is a CLI that does not start or prints no JSON covered with its reason text? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are CRLF result.md files covered? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is a non-git driving tree covered for both modes? [Edge Case, Spec §Edge Cases]

## Non-Functional: Honesty, Offline and Safety

- [x] CHK022 - Does the spec forbid reporting zero endpoints when the poller could not observe (not_supported, poller_unavailable)? [Honesty, Spec §FR-008]
- [x] CHK023 - Is "no network connection, no provider call" stated for both executables? [Security, Spec §FR-010, §FR-012]
- [x] CHK024 - Is the Qt-free / network-free link guard kept for mg_evidence with the poller separated? [Constraint, Spec §FR-010]
- [x] CHK025 - Are registered-mode runs on registered inputs and any holdout access excluded from tests? [Safety, Spec §FR-012, §Edge Cases]
- [x] CHK026 - Are determinism rules (no clock, host or draw except poller timestamps; relative paths) stated? [Determinism, Spec §FR-009]
- [x] CHK027 - Is it stated that the Python oracles stay unchanged in this feature? [Scope, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK028 - Are MG-914 and MG-908 named as predecessors with what is reused? [Dependency, Spec §Assumptions]

## Notes

- Evaluated 2026-12-07 against spec.md, plan.md, data-model.md and contracts/runner-cli.md. CHK008, CHK014 and CHK015
  were unmet at first; the spec now names the equivalence log path, splits the wording report entity and states the
  poller exits.
