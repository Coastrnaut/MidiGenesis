# Check Requirements Checklist: Shortlist near-duplicate filter per-class keep and drop rates

**Purpose**: Unit tests for the requirements of MG-1232 (planted classes, report format, verdict and exit rules, reproduction guard)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are the planted members and their classes named exactly (anchor, three transposed copies, inversion, retrograde)? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Is the anchor melody defined by concrete pitches, rhythm and velocity so the fixture is reproducible? [Completeness, Clarifications]
- [x] CHK003 - Are the per-class fields (kept, dropped, keep rate, drop rate) all listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the per-member output (name, class, decision, nearest distance) specified? [Completeness, Spec §FR-003]
- [x] CHK005 - Are exit codes for pass, verdict failure and bad option specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 - Is the inversion defined by a formula (mirror about the first pitch) rather than a name only? [Clarity, Clarifications]
- [x] CHK007 - Is the drop rule stated precisely (strictly closer than the threshold to any kept item)? [Clarity, Edge Cases, Clarifications]
- [x] CHK008 - Is the order in which the filter sees members fixed? [Clarity, Clarifications]
- [x] CHK009 - Is number formatting (three decimals, `n/a` for an empty class) stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Do the verdict lines of US2 match FR-004 word for word? [Consistency, Spec §US2, §FR-004]
- [x] CHK011 - Is the failure condition consistent between FR-005, FR-006 and the planted CTest of US2? [Consistency]
- [x] CHK012 - Does FR-001 (one shared routine) agree with FR-007 (committed reports unchanged)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Does each acceptance scenario name its CTest (`catalog.lab_shortlist_classes`, `catalog.lab_shortlist_classes_planted`)? [Measurability, Spec §US1, §US2]
- [x] CHK014 - Is the planted defect (a threshold that drops everything) given a concrete value and expected output? [Measurability, Spec §US2, Contract]
- [x] CHK015 - Are SC-001..SC-004 verifiable from test output alone? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is the expected outcome for a non-octave transposition stated honestly (stated as a filter miss rather than assumed dropped)? [Coverage, Spec §US2, Research]
- [x] CHK017 - Is the case "filter keeps everything" covered by a failure rule? [Coverage, Spec §FR-005]
- [x] CHK018 - Is the empty-class case defined? [Edge Case, Edge Cases]
- [x] CHK019 - Is it stated that the size cap is not applied in the class report? [Edge Case, Edge Cases]

## Dependencies and Assumptions

- [x] CHK020 - Is the dependency on MG-253's threshold (0.20) and descriptor stated, with no tuning in scope? [Assumption]
- [x] CHK021 - Is the sharing of the planted set with PG-07 (MG-1231) described without making MG-1231 a predecessor? [Dependency, Assumptions]
- [x] CHK022 - Is the statement that results are measurements and not quality judgements present? [Assumption, Constitution VI]
