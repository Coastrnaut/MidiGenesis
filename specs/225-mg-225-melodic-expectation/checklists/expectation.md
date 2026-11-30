# Expectation Requirements Quality Checklist: MG-225 Melodic expectation

**Purpose**: Unit tests for the melodic-expectation requirements (formula, variant rules, thresholds, independent review, distinctness, baseline)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` = reviewer judged the criterion satisfied. Autonomous defaults: depth Standard, audience PR reviewer.

## Requirement Completeness

- [x] CHK001 Is every component of the expectancy score defined, including the no-p2 and zero-interval cases? [Completeness, Spec §Clarifications]
- [x] CHK002 Does each of the five variants have a numeric, checkable rule? [Completeness, Spec §FR-002..FR-006]
- [x] CHK003 Are the review's scope, reviewer identity type and record location specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 Are the thresholds (0.35, 0.6) and the large-interval boundary (6 semitones) stated once and used consistently? [Clarity, Consistency]
- [x] CHK005 Is "within three notes" for leap compensation defined unambiguously (notes after the leap target)? [Clarity, Spec §FR-003]
- [x] CHK006 Is the phrase segmentation for per-phrase rules defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Do the closing-two-notes exclusions agree between the surprise and repetition rules and the tonic-close rule? [Consistency, Spec §Edge Cases, FR-007]
- [x] CHK008 Is the "not replication of proprietary engines" requirement consistent with the provenance statement (original weights)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 Are reference score values and invariants measurable? [Measurability, Spec §SC-001]
- [x] CHK010 Is the signature matrix defined against named comparison strategies? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Are narrow register, missing tonic, surprise rate 0, metres and missing harmony addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is behaviour specified when a hard rule has no admissible candidate? [Exception Flow, Spec §FR-007]

## Non-Functional, Dependencies and Provenance

- [x] CHK013 Is it explicit that the review is an agent review and not a human listening evaluation? [Assumption, Spec §Clarifications]
- [x] CHK014 Are baseline and earlier round-2 fixtures protected? [Spec §FR-009]
- [x] CHK015 Is there no claim of perceptual validity or quality? [Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
