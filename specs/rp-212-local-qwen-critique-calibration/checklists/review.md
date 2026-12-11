# Review Checklist: Local-Qwen critique calibration (RP-212)

**Purpose**: Unit tests for the requirements text (statistic fixed before the run, runner path and 0-USD loopback
rule, labels from construction, exclusions, outcome-blindness, no quality claim)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are the unit, label, flag rule and class-to-family map required before the run? [Completeness, Spec §FR-002]
- [x] CHK002 Are the primary statistic, its CI method, reps and seed, and every secondary named? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Are model id, temperature, seeds, endpoint and run-time provenance fields (LM Studio version, model file sha256) required? [Completeness, Spec §FR-004]
- [x] CHK004 Are the prompt contents on path B defined exactly? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK005 Is "flagged" defined in a way that the S5a output (fact ids, no locator) supports? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the runner-path choice rule and its timing (dated amendment before the first send) unambiguous? [Clarity, Spec §FR-005]
- [x] CHK007 Are the counts consistent (8 bases, 96 faulted, 104 prompts, 312 sends, 144 units = 96 + 48)? [Consistency, Spec §Clarifications, §SC]

## Requirement Consistency

- [x] CHK008 Do the 0-USD and loopback-only rules agree across Context, FR-009, the Clarifications and the Edge Cases (no substitute model, no remote fallback)? [Consistency]
- [x] CHK009 Is `real_validation fullsong` excluded consistently? [Consistency, Spec §FR-009, Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-005 countable from the record and logs? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Are server down, wrong model, technical send failure, unplantable base, missing fact family and ignored seeds addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the majority rule defined when a seed is excluded or replies are unparsed (ties)? [Gap, Spec §Edge Cases] (fixed: majority over remaining seeds, 1-1 tie = no flag, listed)
- [x] CHK013 Are exclusions limited to technical causes, with no content-based exclusion? [Coverage, Spec §FR-008]

## Labels, Outcome-blindness and Claims

- [x] CHK014 Do labels come from construction only, never from model replies? [Coverage, Spec §US2]
- [x] CHK015 Are forbidden reads and actions now (runs, cells, rulings, holdout, builds, sends) named? [Coverage, Spec §FR-010]
- [x] CHK016 Are quality claims and "listening" claims excluded? [Coverage, Spec §FR-012]

## Notes

- 16/16 ticked after one spec fix (CHK012).
