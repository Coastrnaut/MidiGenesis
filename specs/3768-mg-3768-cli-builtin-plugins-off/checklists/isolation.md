# Isolation and Recording Requirements Checklist: CLI built-in plugins off (MG-3768)

**Purpose**: Unit tests for the requirements of the CLI-arm flag change (isolation, recording, no side effects)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the exact settings text specified, including every plugin name and its value? [Completeness, Spec §FR-002, contracts/settings-text.md]
- [x] CHK002 - Is every place that builds or records the isolation flags named, so none keeps the old text? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the single home of the plugin list and its version note required? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the excluded call sites (usage reader `/usage`) stated with a reason? [Completeness, Spec §Clarifications, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is the order of names in the settings text defined unambiguously? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 - Is "known built-in plugin" defined (source and CLI versions)? [Clarity, Spec §Assumptions, data-model.md]
- [x] CHK007 - Is it clear whether the optional live probe is delivered in this feature or not? [Clarity, Spec §FR-007, User Story 1]

## Requirement Consistency

- [x] CHK008 - Is the ledger scope "every built-in plugin the CLI reports" reconciled with a static list? [Consistency, Spec §Assumptions, research.md R2]
- [x] CHK009 - Do the void-rule requirements stay consistent with the new list (a listed plugin is off, an unlisted one still voids)? [Consistency, Spec §FR-003, Edge Cases]
- [x] CHK010 - Is the new text consistent with the MG-1206 command-line contract it replaces (only the `--settings` value changes)? [Consistency, contracts/settings-text.md]

## Acceptance Criteria Quality

- [x] CHK011 - Does each acceptance criterion AC-1..AC-4 map to a measurable success criterion? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 - Is "prompt bytes unchanged" measurable with a fixed number or comparison? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the behaviour for a future CLI version with an unlisted built-in plugin specified? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the behaviour for a listed name that a CLI version lacks specified? [Edge Case, Spec §Edge Cases]

## Non-Functional (Security, Privacy, Provenance)

- [x] CHK015 - Are "no settings file written" and "no `claude plugin` command" stated as requirements, not only assumptions? [Security, Spec §FR-004]
- [x] CHK016 - Is the recording of the behaviour change for research (versions, no pooling without notice) required? [Provenance, Spec §FR-006]
- [x] CHK017 - Does the probe requirement forbid any network contact and keep the probe out of CI and the gate? [Security, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK018 - Is the evidence for the six names (probe, CONSENT-NOTE) cited? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the pending research ruling on pooling stated as a dependency that does not block this change? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers but does not change them.
