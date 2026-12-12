# Test Reliability and Proof Checklist: Serial tests off the gate's serial chain

**Purpose**: Requirements quality of the sharding, locking and proof requirements of MG-1204
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that the work is done. Evaluated
by the feature agent before analyze (CLAUDE.md "Review checklists before implement").

## Requirement Completeness

- [x] CHK001 - Is the rule that assigns each case or unit to a shard stated for both checks? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 - Is the behaviour without a shard argument specified? [Completeness, Spec §Edge Cases, FR-001]
- [x] CHK003 - Are the names of all eight shard tests and the old-to-new map required? [Completeness, Spec §Clarifications, FR-002]
- [x] CHK004 - Are per-shard isolation needs (work folder, temporary folder) stated? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is "CPU contention" tied to observed evidence rather than assumed? [Clarity, Spec §Background]
- [x] CHK006 - Are the processor reservation and cost values given as numbers? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is it named which counts must add up across shards, and which are only reported? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the bounded wait of the Review hub checks defined (what is waited for, which tests)? [Clarity, Spec §FR-004, US2]

## Acceptance Criteria Quality

- [x] CHK009 - Is the ×20 proof defined with its repeat mode, parallelism and machine-load condition? [Measurability, Spec §FR-005]
- [x] CHK010 - Is the planted-failure proof defined per shard? [Measurability, Spec §US1 scenario 3, FR-005]
- [x] CHK011 - Is the gate-time outcome measurable from named artefacts (gate manifests)? [Measurability, Spec §SC-004]

## Exception and Recovery Coverage

- [x] CHK012 - Is the outcome specified when a test still fails its proof (stays serial with the observed reason)? [Coverage, Spec §FR-005, US2 scenario 2]
- [x] CHK013 - Are timeouts and retries explicitly excluded from change? [Consistency, Spec §FR-007, Clarifications]
- [x] CHK014 - Is the case of a shard left behind by a timeout addressed? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK015 - Is the gate's -j 24 and its interaction with the processor reservation stated as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the file scope bounded, including where test_review_hub's properties live? [Scope, Spec §FR-006]

## Notes

- All 16 items met by the spec after the clarify session of 2026-12-11; no spec change needed.
