# Rhythm Tools Requirements Checklist: MG-190 Rhythm tools

**Purpose**: Requirements-quality review of meter and duration preservation, determinism, candidate safety and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all six tools named with side-effect class and capabilities? [Completeness, Spec Clarifications, contracts/rhythm-tools.md]
- [ ] CHK002 - Are inputs, bounds and defaults specified for every tool? [Completeness, data-model.md]
- [ ] CHK003 - Are error codes defined for every invalid input class (span, groove choice, cycle, window, grid, pitches)? [Completeness, contracts Errors]
- [ ] CHK004 - Is the preservation record (fields and meaning) specified for read-only and candidate tools? [Completeness, Spec §FR-006, §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is the passage defined exactly in ticks with inclusive/exclusive boundaries and meter-dependent bar length? [Clarity, Spec Clarifications]
- [ ] CHK006 - Is "duration preserved" distinguished between passage length (always) and individual note durations (accent, feel kept; template may shorten at a bar line)? [Clarity, Spec §US2]
- [ ] CHK007 - Are accent position rules (downbeat, beat start, backbeat, euclidean step) defined for meters other than 4/4? [Clarity, research D3]
- [ ] CHK008 - Is the polyrhythm layout (cycle, onsets, duration, default pitches) unambiguous? [Clarity, research D4]

## Requirement Consistency

- [ ] CHK009 - Are passage guarantees stated identically for all read-only tools? [Consistency, contracts Guarantees]
- [ ] CHK010 - Is `rhythm.apply` consistent with `generator.apply` (transaction ops, region rules, section override refusal)? [Consistency, research D6]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "meter and duration preserved" be verified by an oracle independent of the implementation? [Measurability, plan Fixtures and oracles]
- [ ] CHK012 - Are SC-001..SC-004 quantified (tools × seeds × meters, 100% thresholds)? [Measurability, Spec Success Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are refusal scenarios (locked track, stale revision, non-rhythm strategy, inexact polyrhythm, oversize window) specified? [Coverage, Spec Edge Cases]
- [ ] CHK014 - Is behaviour for feel transformations that cross a bar line or add ghost notes specified and reported? [Edge Case, Spec Clarifications]
- [ ] CHK015 - Is velocity clamping specified so that it cannot be mistaken for a timing change? [Edge Case, Spec Edge Cases]

## Non-Functional, Security and Dependencies

- [ ] CHK016 - Are result size and note-count bounds stated? [Non-Functional, contracts Guarantees]
- [ ] CHK017 - Is the absence of shell, file, network and process capability and of disk writes stated (offline default)? [Security, Spec §FR-009]
- [ ] CHK018 - Are lock invariants delegated to the transaction engine with typed refusals documented? [Security, Spec §US3]
- [ ] CHK019 - Are reused generators named and declared unchanged, with no new dependency or license impact? [Dependency, Spec Assumptions, plan]
- [ ] CHK020 - Is provenance (seed, parameters, context, strategy) required in results, with no copied grooves or recordings? [Provenance, data-model.md, research]
- [ ] CHK021 - Are evidence requirements (red log, Debug/Release, core-only, goldens limited to added tools) stated? [Evidence, plan Gate]

## Notes

- Items are left unchecked for the lead reviewer.
