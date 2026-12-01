# Project Header Requirements Checklist: MG-397 Global project header

**Purpose**: Unit tests for the requirements of the Studio 2.0 global project header (committed-state truthfulness,
regression, invariants, network, durability, control, privacy, keyboard, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
Depth: standard; audience: lead reviewer at merge.

## Requirement Completeness

- [x] CHK001 - Are all header elements (song, branch, draft/accepted, revision, save state, drafts, providers) enumerated with their source of truth? [Completeness, Spec §FR-001, Data ownership]
- [x] CHK002 - Is every save-model state mapped to exactly one header label, including legacy, read-only and token-less commits? [Completeness, Spec §FR-002, contracts/header-contract.md]
- [x] CHK003 - Are the refresh triggers for the header (document change, save change, routing change, job change) specified? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the retry action for a failed save specified, including where it comes from and when it is hidden? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "no ambiguous saved indicator" made concrete as "Saved only with a committed revision number"? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the difference between "revision shown" and "safe revision" while not saved defined unambiguously? [Clarity, Spec §FR-009]
- [x] CHK007 - Are provider kinds and their labels (Offline, Claude, Local model, Other, Unknown) defined with a derivation rule? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK008 - Is the elision rule for long song and branch names quantified? [Clarity, contracts/header-contract.md]

## Requirement Consistency

- [x] CHK009 - Are the header labels consistent with the MG-310 glossary and MG-313 trust language? [Consistency, Spec §FR-002]
- [x] CHK010 - Is the relationship to the classic status-bar badge consistent (both derived from the same save model, classic unchanged)? [Consistency, Spec §FR-008, Clarifications]
- [x] CHK011 - Do checkpoint (draft) texts avoid claiming a saved revision, consistently with MG-343 ("checkpoints never create versions")? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK012 - Is the state table size (>= 12 situations) and the randomized sequence count (200) stated as measurable criteria? [Measurability, Spec §SC-001, SC-002]
- [x] CHK013 - Is the real-workspace criterion (5 committed edits, revision equals head) objectively verifiable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure scenarios (sticky failure, failure without message, failure without any committed revision) covered? [Coverage, Exception Flow, Edge Cases]
- [x] CHK015 - Is the read-only second-instance scenario covered so that no edit-state label is shown? [Coverage, Spec §US1 scenario 4]
- [x] CHK016 - Is the unknown/unregistered provider profile case specified? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is recovery after reopen covered (header shows the stored head, nothing sent)? [Coverage, Recovery, Gap]

## Invariants, Network, Durability, Control, Privacy

- [x] CHK018 - Is it stated that the header keeps no copy of song state and writes nothing (no lock or revision effect)? [Spec §FR-005, Data ownership]
- [x] CHK019 - Is "no provider, network object or consent prompt" required for building and refreshing the header? [Spec §FR-006, SC-004]
- [x] CHK020 - Is it specified that paid-work pausing on save failure is unchanged (header only reports it)? [Durability, Assumption]
- [x] CHK021 - Are privacy limits on header text (no endpoint origin with credentials, no key, no file path) stated? [Privacy, plan Constitution Check, Gap]

## Accessibility and Keyboard

- [x] CHK022 - Are spoken names and tooltips required for every element, and is colour excluded as the only cue? [Accessibility, Spec §FR-001]
- [x] CHK023 - Is keyboard reachability of the retry action specified (existing Edit > Retry save path)? [Keyboard, Spec §FR-004]

## Evidence and Regression

- [x] CHK024 - Are the regression suites that must stay green (classic save badge, shell, keyboard map, naming, focus) listed? [Regression, Spec §SC-005, plan]
- [x] CHK025 - Is it clear which evidence is automated and that no human or owner walkthrough is claimed? [Evidence, quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; honest save header, explicit-apply inspector, parity-tested dock consolidation, non-modal notifications and single-run command palette cross-checked against tests.
