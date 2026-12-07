# Requirements Review Checklist: `studio stats paired` (MG-899)

**Purpose**: Reviewer check of the requirements quality of MG-899 before implementation (PR review depth, standard)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.
`/speckit-implement` reads these markers and never changes them.

## Oracle parity and operation order

- [x] CHK001 Is the oracle for every output named (which stats.py function, with which arguments and defaults)? [Completeness, Spec §FR-002..FR-005, contracts/stats-paired.md]
- [x] CHK002 Is "equal" defined precisely (same bits on the primary platform, same int/float type, NaN and infinities as null)? [Clarity, Spec §FR-006]
- [x] CHK003 Is the rule for matching stats.py's operation order (CPython sum, plain loops, Python min/max, stable sorts) stated so a reviewer can judge a deviation? [Clarity, research.md D1]
- [x] CHK004 Is the platform scope of bit equality versus tolerance stated consistently with MG-898? [Consistency, Plan §Technical Context]

## Reference fixtures

- [x] CHK005 Are the reference files covered by this feature listed by id, and is the check rule (case tolerance, closed default) named? [Completeness, Spec §FR-007, US2]
- [x] CHK006 Does the parity requirement cover every reference case of those five methods plus named synthetic case classes? [Coverage, Spec §FR-008]
- [x] CHK007 Is a planted perturbation required so the parity comparison is shown able to fail? [Measurability, Spec US2 scenario 3]

## Inputs, refusals and not estimable

- [x] CHK008 Are both input forms (diffs, clusters) and both channels (--params, --data) specified, including the merge rule? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK009 Is every refusal (unknown test, alternative, zero_method, one-sided permutation, bad margin, unknown param, duplicate data key, missing input, unreadable data) tied to an exit code and error code? [Completeness, Spec §FR-009, contracts]
- [x] CHK010 Are the empty and all-zero inputs specified with exact reason texts and the numbers kept from stats.py? [Clarity, Spec US3]
- [x] CHK011 Is the stats.py failure case (Pratt above 300 pairs) specified as an error, not a computed value? [Edge Case, Spec §Edge Cases, research.md D3]
- [x] CHK012 Is the treatment of non-finite, non-numeric and boolean entries defined? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the cluster handling for tests versus HL unambiguous? [Clarity, Clarifications]

## MDE and TOST

- [x] CHK014 Is the MDE's n, power seed, bound, tolerance and the not-reached note text defined? [Clarity, Spec §FR-004]
- [x] CHK015 Is the TOST margin validation and its message specified? [Completeness, Spec US3 scenario 4]

## Registered constants (B1)

- [x] CHK016 Is it specified which params are registered constants and what `overrides` holds when they differ? [Completeness, Spec §FR-010, data-model.md]
- [x] CHK017 Is the permutation seed default (MULTIVERSE_SEED) distinguished from the bootstrap seed? [Clarity, data-model.md]

## Real-shaped captures (condition 9)

- [x] CHK018 Does the spec require every result key to appear in a committed real capture, with a key-presence check that fails for a missing key? [Completeness, Spec §FR-012]
- [x] CHK019 Are the captures restricted to development or synthetic input? [Consistency, Spec §Assumptions]

## Catalog, exit codes, constraints

- [x] CHK020 Are the catalog record elements (closed params schema, result schema id, side effect, exit codes, examples, regenerated docs and client) required? [Completeness, Spec §FR-011]
- [x] CHK021 Is the result schema (mg.stats.paired/1) defined field by field, including optional blocks? [Completeness, data-model.md]
- [x] CHK022 Are the Qt-free core, no standard-library distributions and unchanged stats.py bindings stated? [Consistency, Spec §FR-013]
- [x] CHK023 Is the performance target measurable (input size, time bound)? [Measurability, Spec §SC-004]
- [x] CHK024 Is no-peek (never registered inputs or out/r6-holdout) stated? [Coverage, Spec §Assumptions]
- [x] CHK025 Are the CTest names that prove the feature named in the success criteria? [Traceability, Spec §SC-005]

## Notes

- Evaluated by the feature agent right after generation (CLAUDE.md "Review checklists before implement").
- Evaluation 2026-12-07: 25/25 met after two spec fixes (FR-009 now lists missing input, data-file errors and duplicate keys with their exit codes, CHK009; FR-002 names the permutation seed and its registered constant, CHK017).
