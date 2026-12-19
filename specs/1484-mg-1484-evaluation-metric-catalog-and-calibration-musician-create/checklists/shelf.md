# Requirements Quality Checklist: Analysis shelf (MG-1484)

**Purpose**: Unit tests for the requirements of re-analysis that keeps both results (append-only, no regeneration,
conflict/idempotency, stale/damaged, atomic writes, privacy)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the record's fields and schema name specified? [Completeness, Spec §FR-002, data-model]
- [ ] CHK002 Is "no regeneration" stated as observable facts (head, revision count, score hash)? [Completeness, Spec §FR-003, §SC-002]
- [ ] CHK003 Are the outcomes of storing (stored, already present, conflict) all specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "identical result" defined precisely? [Clarity, Clarifications]
- [ ] CHK005 Is the allowed version text defined (length, characters)? [Clarity, Edge Cases]
- [ ] CHK006 Is the listing order defined? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Do the file layout (clarifications), contract and data model agree? [Consistency]
- [ ] CHK008 Are the error codes named the same in spec, contract and edge cases? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Are SC-001..SC-003 measurable (byte identity, equal tokens and counts, refusal every time)? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are unknown revision, bad version, analyser failure and failed write covered? [Coverage, Edge Cases]
- [ ] CHK011 Are stale and damaged records covered with their codes? [Coverage, Spec §US2]

## Non-Functional and Constraints

- [ ] CHK012 Is atomic writing (no partial file) required? [Spec §Edge Cases, plan]
- [ ] CHK013 Is it stated that records hold no credentials, personal paths or transcripts? [Privacy, Gap]
- [ ] CHK014 Are Qt-free, offline and "no metric or CHART change" stated? [Spec §FR-007]
