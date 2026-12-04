# Research-only Requirements Checklist: Frozen brief and fixture sets

**Purpose**: Unit tests for the requirements of MG-659 (R6-004) at the merge gate (audience: the autonomous feature
agent and the lead at merge; scope: this feature; out of scope per preamble P2)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are all deliverables (briefs, sidecars, songs, seed list, manifest, README, governance check) named with counts and locations? [Completeness, Spec §FR-001..FR-007, Plan §Project Structure]
- [x] CHK002 Does every user story have Given/When/Then acceptance scenarios, including at least one negative scenario? [Completeness, Spec §User Stories 1-5]
- [x] CHK003 Is the content of the manifest (fields, set-hash rule, holdout reference) fully specified? [Completeness, Spec §FR-007, contracts/fixture-manifest.md]
- [x] CHK004 Are the planted defects of the self-test enumerated, one per failure the spec says must be detectable? [Completeness, Spec §SC-004]
- [x] CHK005 Is the authorship record (author kind, model id, date, LLM-written statement) required and its content defined? [Completeness, Spec §FR-007, Clarifications Q1]

## Requirement Clarity

- [x] CHK006 Are the three stacked-constraint levels defined by exactly which targets each level states in prose? [Clarity, Spec §FR-003]
- [x] CHK007 Is "stated in the prose" defined by a decidable rule for each target (tempo, metre, key, length, sections)? [Clarity, Plan §Design 3]
- [x] CHK008 Is "paraphrased, not the X2 template" made measurable? [Clarity, Spec §FR-001, Plan §Design 4]
- [x] CHK009 Is "from the seed family 20261203" defined by a reproducible draw procedure? [Clarity, Spec §FR-004, Plan §Design 1]
- [x] CHK010 Is "fixture changes after a registered run" defined: which records are compared and which deviation entry clears a mismatch? [Clarity, Spec §FR-009, contracts/fixture-manifest.md]
- [x] CHK011 Is "not derived from a copyrighted song" expressed as checkable rules without claiming an originality guarantee? [Clarity, Spec §FR-010, Constitution VI]

## Requirement Consistency

- [x] CHK012 Do the spec, Clarifications and plan agree on the sealed holdout count (30 briefs, 30 sidecars, 12 songs)? [Consistency, Spec §Clarifications, Plan §Assumptions]
- [x] CHK013 Do the songs' required properties agree with the sidecar fields they must match (key, tempo, metre, bars, sections)? [Consistency, Spec §FR-005, data-model.md]
- [x] CHK014 Are the CTest name, its success line and its regex consistent across spec, plan, contract and quickstart? [Consistency, Spec §FR-011]

## Existence (every named item exists or is created here)

- [x] CHK015 Do the referenced R6-245 artefacts (schema, seal file) exist on main, and does the spec say they are used unchanged? [Existence, Spec §FR-002, §FR-008]
- [x] CHK016 Is every command, file and CTest that the spec or plan names either existing or listed as created by this feature? [Existence, Plan §Project Structure]
- [x] CHK017 Is the registered-run key (`fixture_set_sha256`) documented for the later runner feature, since no runner exists yet? [Existence, Dependency, Spec §Assumptions]

## Traceability

- [x] CHK018 Does every acceptance scenario map to the named test `governance.r6_fixture_manifest` and to an evidence file under .autonomy/evidence/MG-659/? [Traceability, Spec §FR-011, §SC-005]
- [x] CHK019 Is the feature traced to its inventory rows (inventory.md §C01 R1/R4 and the candidate "24 briefs" and "paraphrased briefs" work) and to its ledger record (MG-659, R6-004, batch 4)? [Traceability, Plan §Summary]

## Constraints and scope

- [x] CHK020 Is the "no product change beyond test registration" boundary stated (no src/, no CMake change except the test)? [Scope, Spec §FR-012]
- [x] CHK021 Are offline, zero-outbound, 0 USD and no-credentials-in-evidence constraints stated? [Constraints, Spec §FR-012, Clarifications Q4]
- [x] CHK022 Is the rule that the sealed holdout files are never opened or copied stated as a requirement, not only an assumption? [Constraints, Spec §FR-008]
- [x] CHK023 Is the line-ending edge case (hashes over committed LF bytes on Windows) addressed? [Edge Case, Spec §Edge Cases]

## Notes

- Domain set: research-only (preamble S4). Items are evaluated in step 4.1 against spec.md, plan.md and contracts.
