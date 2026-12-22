# Honest Sources Checklist: critique check sources and error rates

**Purpose**: Are the requirements for sources, citations and rates complete, clear and testable?
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was reviewed against the spec, plan and contract and is good enough; it says nothing about code.

## Requirement Completeness

- [x] CHK001 Is every part of a source entry named, with the rule for a missing part? [Completeness, Spec FR-001]
- [x] CHK002 Is it stated where bars come from and what a whole-song fact shows? [Clarity, Spec FR-001]
- [x] CHK003 Are the three citation counts and their overlap defined? [Completeness, Spec FR-002, Clarifications]
- [x] CHK004 Is the numerator and denominator of each rate defined? [Clarity, Spec FR-006]
- [x] CHK005 Is every refusal of bad input named with its exit code? [Completeness, Contract]

## Requirement Clarity

- [x] CHK006 Is a citation defined so that a longer id cannot match a shorter one? [Clarity, Spec FR-002, US2-2]
- [x] CHK007 Is the result for an empty total defined as not available instead of 0? [Clarity, Spec FR-007]
- [x] CHK008 Is the label of a production claim given for the numeric and the taste case? [Clarity, Spec FR-008, US4]

## Requirement Consistency

- [x] CHK009 Does the unchanged-default rule cover the command, the tool and stored results? [Consistency, Spec FR-003, SC-002]
- [x] CHK010 Is the same content required from the command and the tool? [Consistency, Spec FR-004]

## Coverage and Non-Functional

- [x] CHK011 Are read-only, offline, no storage and the limits for AI roles stated? [Coverage, Spec FR-009, FR-010]
- [x] CHK012 Are empty input, a split labelled text and a finding without values covered? [Edge Case, Spec Edge Cases, FR-005]
- [x] CHK013 Is each success criterion measurable, with planted faults named? [Measurability, SC-001 to SC-004]
- [x] CHK014 Are the parts owned by other features listed so that nothing is built twice? [Scope, Spec Context]
