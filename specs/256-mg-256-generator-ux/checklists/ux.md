# Generator UX Requirements Checklist: MG-256 Generator UX

**Purpose**: Release-gate review of requirement quality for discovery, preview/apply, pins, export and accessibility
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: Reviewer-owned (lead). `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads this state but never changes it.

## Requirement Completeness

- [x] CHK001 - Are all filters (text, category, role, seed policy, include disabled) and their combination rule specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all details fields shown for a selected strategy enumerated, including the seed-policy reason? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the preview inputs (parameters, seed, role, target, region) and outputs (notes, count, fingerprint) fully specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the pins file format specified with its validation and error codes? [Completeness, Spec §Clarifications, §FR-007]

## Requirement Clarity

- [x] CHK005 - Is text matching defined precisely (case, word splitting, fields searched, ordering)? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "does not change the document" for preview defined as byte identity? [Clarity, Spec §SC-002]
- [x] CHK007 - Is the comparison content (which metrics, ordering, no judgement wording) defined? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are default target track, role and bar region defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Are preview and apply required to produce the same notes for the same request? [Consistency, Spec §FR-004, §FR-006]
- [x] CHK010 - Are GUI and CLI query results required to agree for the same query? [Consistency, Spec §SC-001]
- [x] CHK011 - Are pins semantics consistent between studio settings and the CLI pins file? [Consistency, Spec §FR-007]

## Accessibility and Keyboard

- [x] CHK012 - Is an accessible name required for every interactive control, including table views and their corner buttons? [Accessibility, Spec §FR-010]
- [x] CHK013 - Are keyboard paths specified for the whole find-preview-apply-export flow (shortcuts, mnemonics, Enter, tab order)? [Accessibility, Spec §FR-010, §US5]
- [x] CHK014 - Is the measurable acceptance for keyboard-only operation stated? [Measurability, Spec §SC-003]

## Locks and Transactions

- [x] CHK015 - Is apply required to be one undoable step through the existing document path? [Constitution IV, Spec §FR-006]
- [x] CHK016 - Are refusal behaviours for locked tracks and role/type mismatches specified with user-visible messages? [Exception Flow, Spec §US3, §Edge Cases]
- [x] CHK017 - Is preservation of locked notes and out-of-region events stated for apply? [Constitution IV, Spec §FR-006]

## Edge Cases

- [x] CHK018 - Are strategy refusal, empty preview, disabled strategies and malformed pins covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the empty search result state specified? [Edge Case, Spec §US1]

## Non-Functional, Offline and Regression

- [x] CHK020 - Is the filtering latency target quantified and measurable? [Performance, Spec §SC-005]
- [x] CHK021 - Is the absence of network access stated for GUI and CLI paths? [Constitution II, Spec §FR-011]
- [x] CHK022 - Are headless tests required for selection and export, and native Qt interaction tests for the panel? [Acceptance, Spec §SC-001..SC-004]
- [x] CHK023 - Are regressions of existing panels, catalog fixtures and baseline required? [Regression, Spec §FR-011]
- [x] CHK024 - Is the red-phase evidence requirement stated for both core and GUI tests? [Constitution V, Plan §Constitution Check]

## Notes

- Generated autonomously with defaults: audience lead reviewer, depth release gate.
- All items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked typed pipeline stages with per-stage seeded streams and lock-aware transactional apply, the discovery lab's deterministic enumeration with honest unsuccessful cycles kept, and the Generators dock (preview identical to apply, one undo step, accessible names and keyboard shortcuts on every control).
