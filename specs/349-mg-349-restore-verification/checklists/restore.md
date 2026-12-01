# Restore Requirements Checklist: MG-349 Restore verification

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (verification before opening, original safety)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are all checks that precede opening a backup enumerated (files, hash, integrity, schema, summary, every version's content)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the order of checks, copy, open and publish specified? [Completeness, data-model.md]
- [ ] CHK003 - Is the restore record (event kind and payload) specified? [Completeness, Spec §FR-003, data-model.md]

## Requirement Clarity

- [ ] CHK004 - Is "referenced blobs" defined as the content each version refers to, read and hash-verified? [Clarity, Clarifications]
- [ ] CHK005 - Is "original unchanged" defined with a measurable comparison? [Clarity, Spec §SC-003, Clarifications]
- [ ] CHK006 - Is the accepted schema range stated (1..supported version) with the older-schema behavior? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [ ] CHK007 - Is keeping the workspace identity consistent with MG-318 identity rules and the project lock per folder? [Consistency, Spec Assumptions]
- [ ] CHK008 - Are error codes consistent with MG-347's `ws.backup.*` codes? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are refusals defined for flipped bytes, truncation, manifest change, missing content with a matching manifest, newer schema and an existing target? [Coverage, Spec US2]
- [ ] CHK010 - Is cleanup after a failure part-way through (after the copy) specified? [Recovery, Spec §FR-004]
- [ ] CHK011 - Are extra files or links in the backup folder addressed? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [ ] CHK012 - Is it stated that verification never writes the backup and restore never opens the original writable? [Completeness, Spec §FR-004, FR-005]
- [ ] CHK013 - Are keyboard access and a plain result message specified for the studio command? [Accessibility, Spec §FR-007]
- [ ] CHK014 - Are messages required to omit absolute paths? [Privacy, Spec §FR-006]
- [ ] CHK015 - Is "no network" stated or implied for restore? [Gap]

## Dependencies and Evidence

- [ ] CHK016 - Is the dependency on MG-347 verification explicit, with the corruption cases labelled as injected by the test? [Dependency, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
