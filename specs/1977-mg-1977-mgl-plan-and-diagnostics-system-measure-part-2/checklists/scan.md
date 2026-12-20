# Plan Artist-Name Scan Requirements Quality Checklist: MG-1977

**Purpose**: Validate that the scan's matching rules, deny-list privacy and refusal flow are specified completely and unambiguously
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact set of imitation phrases listed, rather than described by example? [Completeness, Spec §FR-004]
- [x] CHK002 - Is the format of the owner's deny-list text (lines, comments, blanks, trimming) fully specified? [Completeness, Spec §FR-005]
- [x] CHK003 - Is it specified which part of the plan text is scanned (TITLE, comments, every line)? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the content of a refusal reason (code, location form, message) specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is "whole-word" defined by which neighbouring characters end a word? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "case-insensitive" bounded (ASCII folding only) so non-ASCII behaviour is unambiguous? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK007 - Is "before realisation" tied to a concrete step in the planner flow? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the narrower phrase list reconciled with the brief's wider imitation list, with the reason stated? [Consistency, Assumptions]
- [x] CHK009 - Are the Functional Requirement ids in order and each stated once? [Consistency, Spec §Requirements]

## Acceptance Criteria Quality

- [x] CHK010 - Do the success criteria name the planted cases (upper, lower, mixed case; embedded short name) that decide pass or fail? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Is the "no change for clean plans" outcome measurable against existing tests? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are multi-word entries with irregular spacing addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the behaviour for an empty list and for very short entries defined? [Edge Case, Spec §FR-005]
- [x] CHK014 - Is the flow after a refusal (repair turn, no new stop rule) specified? [Exception Flow, Spec §Clarifications]
- [x] CHK015 - Is behaviour with several hits in one plan specified (one reason per hit, order, limit)? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is it specified that the deny list never appears in the repository, reasons, records or logs? [Privacy, Spec §FR-007, §FR-009]
- [x] CHK017 - Are the offline, deterministic and Qt-free constraints stated? [Constraint, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK018 - Is the source of the deny list at run time (caller data, CLI wiring out of scope) stated as an assumption? [Assumption, Spec §Assumptions]
