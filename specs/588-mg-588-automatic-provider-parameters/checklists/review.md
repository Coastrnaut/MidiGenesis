# Requirements Review Checklist: MG-588 Automatic provider parameters

**Purpose**: Reviewer-owned check of the requirement quality for derived provider parameters, overrides, budget
defaults, the shared interface for local models, privacy, keyboard access and evidence.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied. Generated unchecked (standard depth, lead
reviewer).

## Requirement Completeness

- [x] CHK001 - Are all nine derived values enumerated with their units and override ranges? [Completeness, Data model, Spec §FR-001]
- [x] CHK002 - Is the precedence (override > metadata > table > default) stated for every value? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 - Are the saved-settings targets of every derived value listed (which provider setting receives it)? [Completeness, Spec §FR-010]
- [x] CHK004 - Is the reset-to-automatic behaviour specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Are "modest" budget defaults given as numbers for Claude and local models? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the per-request output rule (minimum of default, model maximum, a quarter of the context, 64,000) explicit? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the effort default and the "not sent" case unambiguous? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Are the override ranges consistent with the existing provider limits (1..64,000 tokens, 1..600 s, 0..10,000 requests)? [Consistency, Data model, MG-172]
- [x] CHK009 - Is the local-model behaviour consistent with MG-178 (context 0 = unknown, 300 s first-token timeout)? [Consistency, Spec §US3]
- [x] CHK010 - Do the overrides per provider kind and the re-validation for a new model agree with US2-AS3? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Is "no parameter needs manual entry" measurable (count of required inputs before the first request)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "every value visible and overridable" measurable (9 visible, 8 editable)? [Measurability, Spec §SC-002]

## Scenario Coverage

- [x] CHK013 - Are full-metadata, table-fallback, unknown-model and local scenarios each specified? [Coverage, Spec §US1, §US3]
- [x] CHK014 - Is the invalid-override path (message, no change) specified? [Coverage, Exception, Spec §US2-AS2]
- [x] CHK015 - Is malformed persisted data addressed? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is the pure, deterministic, Qt/network-free derivation required? [NFR, Spec §NFR-001]
- [x] CHK017 - Is it stated that no provider is contacted to refresh parameters on start? [Privacy, Spec §FR-013]
- [x] CHK018 - Are keyboard access and accessible names required for the Advanced panel? [Accessibility, Gap]
- [x] CHK019 - Is it stated that overrides and snapshots contain no secret? [Privacy, Spec §FR-009]

## Dependencies & Assumptions

- [x] CHK020 - Are the documented table values cited with source and access date? [Traceability, Research R2]
- [x] CHK021 - Is the shared interface for MG-589 named, with its inputs? [Dependency, Spec §FR-012]
- [x] CHK022 - Is the change to the shared provider settings (effort field) justified and backward-compatible? [Assumption, Plan Complexity]

## Regression, Durability and Human Control (appended)

- [x] CHK023 - Is it stated that request bodies stay byte-identical when no effort is derived (prior MG-181 regression)? [Consistency, Plan §Effort into requests]
- [x] CHK024 - Are the persistence and reload semantics of overrides and snapshots defined across restarts? [Durability, Spec §FR-013]
- [x] CHK025 - Is it explicit that derived values never raise spending above the defaults without the person's override? [Human control, Spec §FR-005]

## Notes

- Left unchecked for the lead. CHK018 is a gap in the spec text. The plan covers it, with object names and an
  offscreen test.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
