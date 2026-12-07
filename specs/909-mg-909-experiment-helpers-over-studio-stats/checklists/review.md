# Requirements Review Checklist: MG-909 helpers and recording step

**Purpose**: Unit tests for the requirements of the shared helpers, the recording step and its refusals, condition 9,
the no-peek input rules and the equivalence claims (reviewer-owned; `[x]` means the requirement text meets the item).
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

## Requirement Completeness

- [x] CHK001 Are all five helpers named in the Round 7 plan (`write`, `S`, `paired_test`, `one_sample_test`, `proportion_test`) specified with inputs and return values? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Is every old copy the helpers replace (`clean`, `write`, `one_sided`, `shift`, `mde_at`, `tost_row`) mapped to a helper or view? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK003 Are the fields of a recorded listing line fully enumerated? [Completeness, Spec §FR-008]
- [x] CHK004 Is the manifest change specified, including what must not change? [Completeness, Spec §FR-009]
- [x] CHK005 Are all refusal reasons and their evaluation order specified? [Completeness, Spec §FR-010]
- [x] CHK006 Are the call-log difference kinds defined? [Completeness, Spec §FR-011]
- [x] CHK007 Are the planted statistics fixtures named concretely (cases and count), not just "planted fixtures"? [Clarity, Spec §FR-013]
- [x] CHK008 Are the evidence logs of row O10 named? [Gap, Spec §FR-013]

## Requirement Clarity

- [x] CHK009 Is the method choice rule (Wilcoxon versus sign) stated by a testable condition? [Clarity, Spec §FR-003]
- [x] CHK010 Is the Hodges-Lehmann row's default (on or off) stated consistently with the views that need it? [Consistency, Spec §FR-003, §FR-005]
- [x] CHK011 Is the `n` of the TOST view defined relative to the old `len(d)`? [Clarity, Spec §FR-005]
- [x] CHK012 Is "fails" for `S` defined (exit code, timeout, `ok` false)? [Clarity, Spec §FR-002]
- [x] CHK013 Is "run id" defined and is its uniqueness rule stated? [Clarity, Assumptions]
- [x] CHK014 Is the option-to-argument mapping of `S` complete (bool, None, lists, objects, reserved options)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK015 Do the clarified file layout (recorded/, stats-inputs/) and FR-007/FR-008 agree? [Consistency, Clarifications, Spec §FR-007, §FR-008]
- [x] CHK016 Is the recording rule for registered mode consistent with section 5.5 (own folder, own run id) and with FR-014's test-only D/S/P rule? [Consistency, Clarifications, Spec §FR-014]
- [x] CHK017 Is the "unchanged attempt lines and return values" claim consistent with the new technical-failure line (only appended on a reader refusal)? [Consistency, Spec §FR-008, §FR-010]
- [x] CHK018 Does the manifest block avoid adding a comparator identity field (top-level `_sha256`), consistent with MG-907 FR-001? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK019 Are SC-001..SC-004 countable (0 differing fields, equal counts, 7 of 7)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK020 Does each user story have Given/When/Then scenarios covering its FRs? [Acceptance Criteria, Spec §US1, §US2]
- [x] CHK021 Is the note-text exclusion of the MDE comparison stated, so SC-001 is not contradicted by wording differences? [Clarity, Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK022 Are timeout, crash and empty-stdout calls covered for recording? [Edge Case, Spec §Edge Cases]
- [x] CHK023 Are not-estimable statistics inputs covered (no Python fallback)? [Edge Case, Spec §Edge Cases]
- [x] CHK024 Are non-studio calls (mcp, setup, legacy) explicitly scoped out of recording? [Coverage, Spec §Edge Cases]
- [x] CHK025 Is the missing-listing case (no manifest of the same run) covered? [Coverage, Spec §FR-010]

## Non-Functional: privacy, no-peek, honesty

- [x] CHK026 Are allowed inputs restricted to D/S/P with seeds outside `run_seeds`, no `--bin-root`, no registered mode, no holdout/backup/sealed/main fixtures? [Security, Spec §FR-014]
- [x] CHK027 Is it stated that recorded listings and argv carry no absolute path inside or outside the root? [Privacy, Gap, Spec §FR-008]
- [x] CHK028 Is the "no statistics in Python helpers" constraint testable by a stated source check? [Measurability, Spec §FR-006]
- [x] CHK029 Is condition 9 stated with the exact key list and a failing rule when a key is never emitted by the real studio? [Completeness, Spec §FR-012]
- [x] CHK030 Is a refusal recorded (never silent), and is the outcome rule after a refusal stated? [Honesty, Clarifications, Spec §FR-010]

## Dependencies and Assumptions

- [x] CHK031 Are the MG-899/MG-900 contract dependencies and the "implement after they are on main" rule documented? [Dependency, Assumptions]
- [x] CHK032 Is the baseline revision of the equivalence named or its selection rule stated? [Assumption, Spec §US2, Assumptions]
- [x] CHK033 Is it stated that the old copies and analyses stay unchanged in this feature? [Scope, Spec §FR-015]

## Notes

- The agent evaluates every item against spec, plan and contracts before `/speckit-analyze` (CLAUDE.md lesson
  2026-12-03) and fixes the spec where an item fails.
- Review pass 1 (agent, 2026-12-07): 28 items met as written. Fixed in the spec: CHK007 and CHK008 (FR-013 names the
  six difference lists, the three proportion cases and the O10 evidence logs), CHK010 (FR-003: HL row on by default),
  CHK011 (FR-005: TOST `n` defined against the old `len(d)`), CHK027 (FR-008: no absolute path in argv). 33 of 33 met.
