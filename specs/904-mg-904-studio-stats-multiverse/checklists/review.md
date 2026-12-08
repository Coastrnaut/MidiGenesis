# Review Checklist: `studio stats multiverse` (MG-904)

**Purpose**: Requirements-quality review before implement: curve parity, SVG bytes, raw-table hash checks (E39 pinned
behaviour), declaration validation, frozen estimate resolution, catalog/envelope, condition 9, evidence
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item (not that code is done). Evaluated by the
slot-5 agent at the reviewer's request (autonomous run); items that failed were fixed in spec.md first.

## Curve parity

- [x] CHK001 Is the oracle (stats.specification_curve with its four arguments) named for the curve? [Completeness, Spec FR-003]
- [x] CHK002 Is "equal" exact (bit for bit) and are NaN/infinities mapped to null? [Clarity, Spec FR-003]
- [x] CHK003 Are the draw sources of all randomized steps specified (sample, permutation, bootstrap streams and seeds)? [Completeness, Spec FR-005]
- [x] CHK004 Is the sampling rule above 512 specifications and the preregistered inclusion specified? [Clarity, Spec US1, FR-005]
- [x] CHK005 Is the declaration hash serialization defined exactly? [Clarity, Spec Edge Cases]
- [x] CHK006 Are the parity case classes enumerated (planted, >512, first_seed, cluster_percentile both sides, not-estimable, refusals)? [Coverage, Spec FR-007]

## SVG

- [x] CHK007 Is byte identity of the SVG required with its hash in the result? [Measurability, Spec FR-004, SC-002]
- [x] CHK008 Are the flat-range and escaping edge cases specified? [Edge Case, Spec US2, Edge Cases]

## Raw-table hash (E39 pinned behaviour)

- [x] CHK009 Are both hash checks (declaration raw_sha256, manifest raw_tables) required with their order? [Completeness, Spec FR-002]
- [x] CHK010 Are the refusal texts given verbatim for each mismatch class? [Clarity, Spec US3]
- [x] CHK011 Is it stated that the raw table is accepted only as a file so the hash covers the stored bytes? [Consistency, Spec Clarifications]

## Declaration and frozen estimate

- [x] CHK012 Are validation problems specified as the stats.py texts joined by "; "? [Clarity, Spec US4, FR-002]
- [x] CHK013 Is the frozen-estimate precedence (result.json, declaration, param) and its conflict rule defined consistently between FR-002, FR-003 and Clarifications? [Consistency, Spec FR-002, FR-003, Clarifications]
- [x] CHK014 Is baseline identity defined with its inputs (hand-built tables, hand-written estimate) and proving test? [Measurability, Spec FR-008]
- [x] CHK015 Is the E39 sign-zero rule explicitly out of scope of the command? [Scope, Spec Clarifications]

## Catalog, envelope, errors

- [x] CHK016 Are catalog presence on both hosts, schemas, read side effect, exit codes, examples and regenerated artifacts required? [Completeness, Spec FR-010]
- [x] CHK017 Are the result schema name and keys defined? [Clarity, Spec Key Entities]
- [x] CHK018 Are exit and diagnostic codes given for params, data and oracle errors, and is "nothing written" stated? [Completeness, Spec FR-009]
- [x] CHK019 Is the overrides rule for resamples stated? [Consistency, Spec FR-012]
- [x] CHK020 Does the spec require every result key in a real capture (condition 9)? [Completeness, Spec FR-010]

## Non-functional, evidence and scope

- [x] CHK021 Is the performance target quantified (512 specifications under 60 s)? [Measurability, Spec SC-004]
- [x] CHK022 Is the evidence named (ctest logs, equivalence log)? [Completeness, Spec FR-013]
- [x] CHK023 Are the input classes limited to planted and synthetic tables (no registered result, no holdout)? [Assumption, Spec Assumptions]
- [x] CHK024 Is it stated that file placement stays with the caller and stats.py stays unchanged? [Scope, Spec Assumptions, FR-011]

## Notes

- Fixed before ticking: CHK014 (baseline tables and hand-written estimate named), CHK018 (oracle error exit 1, nothing
  written), CHK022 (evidence, FR-013).
