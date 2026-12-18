# Design Artifacts Requirements Quality Checklist: MG-3620

**Purpose**: Requirements quality of the backfilled design artifacts (research.md, data-model.md,
contracts/diagnostics.md, quickstart.md) against spec.md and amendments/001.md
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Requirement Completeness

- [x] CHK001 Does the contract list a code, severity and phase for every diagnostic named in FR-1..FR-7, FR-15 and FR-23? [Completeness, Spec FR-1..FR-7, FR-15, FR-23]
- [x] CHK002 Are the JSON finding fields of FR-8 listed in the data model with the meaning of each? [Completeness, Spec FR-8]
- [x] CHK003 Are all surfaces that show the findings (chart check, MCP chart.check, midi-export) named with their behaviour? [Completeness, Spec Scenarios 1-2, FR-8]
- [x] CHK004 Is the selector output schema (mg.chart.selection/1) documented with every field and status value? [Completeness, Amendment 001 FR-28]

## Requirement Clarity

- [x] CHK005 Is the text form of a finding given exactly, with an example? [Clarity, Spec FR-8]
- [x] CHK006 Is the phase of each error defined (read for the two that stand in for reading refusals)? [Clarity, Spec FR-8]
- [x] CHK007 Is the order of the selector's reasons and its ranking stated without ambiguity? [Clarity, Amendment 001 FR-27]

## Requirement Consistency

- [x] CHK008 Are the check rules versions in the contract and research consistent with FR-9 and FR-19, and is the later move to mgchart-check/6 attributed to its own id? [Consistency, Spec FR-9, FR-19]
- [x] CHK009 Do the artifacts state consistently which step-1 warnings a CHART 3 chart no longer fires? [Consistency, Spec FR-12..FR-17]
- [x] CHK010 Is the FR-6 severity split (warning where accepted, error where refused) the same in the data model and the contract? [Consistency, Spec FR-6]

## Acceptance Criteria Quality

- [x] CHK011 Is the byte-identity evidence (the MIDI golden, its source revision and the test that reads it) named? [Measurability, Spec SC-2, SC-4, SC-7]
- [x] CHK012 Does the quickstart name a test for each success criterion it claims (SC-1, SC-2, SC-5, SC-6, SC-8..SC-10)? [Traceability, Spec SC-1..SC-10]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the CHART 3 opt-in rule (and that charts without it read as before) stated as the reason no existing song moves? [Coverage, Spec Step 2, SC-4]
- [x] CHK014 Are the edge rules of the assumptions (pattern copies, FR-3 once per pattern, rest-only @ counted only by FR-4) carried into the data model? [Coverage, Spec Assumptions]
- [x] CHK015 Is an unknown CHART version covered (refusal code and the single finding)? [Edge Case, Spec FR-23]

## Non-Functional Requirements and Dependencies

- [x] CHK016 Is it stated that warnings never change an exit code, acceptance or delivery? [Non-functional, Spec FR-9, FR-18]
- [x] CHK017 Are the alternatives rejected in research tied to a requirement (FR-9 byte identity, FR-8 one message)? [Traceability, Gap]
- [x] CHK018 Is it stated that the selector adds no public command, and that a command would need a new id? [Dependency, Amendment 001 Assumptions]

## Notes

- Review 2026-12-18 (slot-4): all 18 items met. CHK012 was not met at first (the quickstart did not name SC-3, SC-4,
  SC-7 or SC-8..SC-10 separately); quickstart.md was fixed before ticking.

- `/speckit-implement` reads checklist state but does not modify markers.
