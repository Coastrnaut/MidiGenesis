# Baseline Requirements Quality Checklist: Musical, DAW and cost baselines

**Purpose**: Unit tests for the MG-1010 requirements (reader independence, definitions, staging, safety rules, exits)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that it is implemented. Evaluated
autonomously by the feature agent per the lead brief; spec fixes recorded below.

## Requirement Completeness

- [x] CHK001 Does the spec require tempo and notes to come from the generated file via the independent reader and forbid the project file, plan and generator metadata? [Completeness, Spec §FR-003]
- [x] CHK002 Are the five development cases named with their requested tempo, key and seed? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 Are all record columns enumerated, including counts and failure status? [Completeness, Spec §FR-004]
- [x] CHK004 Are the later AC05 record fields named so the owner session has a defined target? [Completeness, Spec §FR-009]
- [x] CHK005 Are the later AC06 record fields named, including uncertain charges and assumptions? [Completeness, Spec §FR-010]
- [x] CHK006 Is sign-off marking specified so the feature cannot certify its own baseline? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK007 Is "measured tempo" defined (first tempo at tick 0, BPM, three decimals, default 120 when absent)? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK008 Is the tempo deviation formula stated with sign and unit? [Clarity, Spec §Assumptions]
- [x] CHK009 Is "pitched note" defined, including drum channel and zero-velocity note-ons? [Clarity, Spec §Assumptions]
- [x] CHK010 Is the in-scale reference defined as the requested key for the whole file, with the supported modes listed? [Clarity, Spec §FR-005, §FR-013]
- [x] CHK011 Is the out-of-scale listing format (names, counts, order, empty value) specified? [Clarity, Spec §FR-004]
- [x] CHK012 Is the listener scope text given verbatim? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK013 Do the acceptance scenario numbers (100 vs 120 BPM → -16.667%; 8 of 10 → 0.800) agree with the stated formulas? [Consistency, Spec §US1]
- [x] CHK014 Are the exit rules consistent between the clarifications, FR-013 and the acceptance scenarios (record, not judge)? [Consistency, Spec §FR-013, §US1/AC5]
- [x] CHK015 Is the case/status location consistent between Clarifications, FR-002 and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 Are the success criteria countable (five rows, exact equality to three decimals, zero scores, byte identity)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK017 Is "no quality score" stated as an absence that can be checked (no score, rank or grade column)? [Measurability, Spec §FR-006, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK018 Are failure scenarios (generation failure, unreadable file) covered with an outcome? [Coverage, Spec §US1/AC5]
- [x] CHK019 Are input errors (unsupported mode, duplicate case) covered with exit 2? [Coverage, Spec §Edge Cases, §FR-005]
- [x] CHK020 Are no-tempo, no-pitched-notes, drums-only and several-tempo files addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 Is a stale file from an earlier run excluded from measurement? [Edge Case, Spec §Edge Cases]

## Non-Functional, Safety and Staging

- [x] CHK022 Are offline, no-provider, no-real_validation and no-paid-run constraints stated? [Spec §FR-001, Staging]
- [x] CHK023 Is the prohibition on simulating a DAW host stated, with an unavailable host recorded `unverified`? [Spec §FR-009, §US2/AC2]
- [x] CHK024 Is reading RC1 spend, attempts or holdout material forbidden before X06? [Spec §FR-010, §US3]
- [x] CHK025 Are determinism and path privacy stated for outputs? [Spec §FR-012, §SC-005]
- [x] CHK026 Is the build identity required so different builds are not merged? [Spec §FR-007]

## Dependencies & Assumptions

- [x] CHK027 Are the CLI options the cases rely on (`--tempo`, `--key NOTE:mode`) stated as an assumption and probed? [Assumption, checklists/requirements.md Notes]
- [x] CHK028 Is the predecessor MG-1009 (build identity form) and the parity role for F13..F20 stated? [Dependency, Spec §Input]

## AC04 residual update (2026-12-20)

- [x] CHK029 Are the meter and form request columns, their `-` meaning and the accepted formats specified? [Completeness, Spec §FR-002, Clarifications 2026-12-20]
- [x] CHK030 Is the odd-meter case fully named (preset, tempo, key, meter, form, seed) so it is distinguishable from the five 4/4 cases? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK031 Is the measured bar count defined from ticks and time-signature events, including a partial last bar and a missing time signature? [Clarity, Spec Clarifications, §Edge Cases]
- [x] CHK032 Are measured sections defined so labels alone never count as content (lengths from ticks, notes from note events)? [Clarity, Spec §FR-004, §FR-013]
- [x] CHK033 Is `sections_match` defined for every state (no form, equal, unequal, fractional, no markers)? [Coverage, Spec §FR-004, §Edge Cases]
- [x] CHK034 Is "roles" defined (which tracks count, order, separator, empty value)? [Clarity, Spec Clarifications, §FR-004]
- [x] CHK035 Is the modulation case's status, reason and review marking stated, with no simulated modulation? [Completeness, Spec §FR-008, §SC-004]
- [x] CHK036 Is v1 case-table compatibility stated, and are bad meter and bad form input errors? [Edge Case, Spec Clarifications, Contract]
- [x] CHK037 Do FR-003/FR-013 (no generator metadata, no key-signature or text events) stay consistent with reading markers and track names only as labels? [Consistency, Spec §FR-003, §FR-013]
- [x] CHK038 Do the planted self-test cases cover the new columns with hand-computable values? [Measurability, Spec §FR-011, §US1/AC6, §SC-002]
- [x] CHK039 Do determinism and path-privacy requirements still cover the new columns (byte-identical rerun)? [Consistency, Spec §FR-012, §SC-005]
- [x] CHK040 Are the DAW and controller-survival residuals explicitly out of this feature with their later home named? [Scope, Spec Clarifications, amendments/001.md]

## Notes

- Fixes made during evaluation: FR-004 gained the out-of-scale format (CHK011); FR-014 added for `needs_review`
  sign-off marking and the status entity gained the column (CHK006).
- Fixes made during the 2026-12-20 evaluation: the roles clarification gained `(unnamed)` and the character
  replacement (CHK034); FR-003 now points to FR-013's label exception so the two do not conflict (CHK037).
