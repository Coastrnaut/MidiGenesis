# MCP Authoring and Keeping Work Checklist: MCP authoring and keeping work

**Purpose**: Reviewer-owned requirements-quality audit (unit tests for the requirements, not for the code)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the
implementation is done. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is every call of the approved-export journey named, counted and bounded to at most 4? [Completeness, Spec §Clarifications, SC-001]
- [x] CHK002 - Are inputs of every new tool specified as closed schemas with opaque-id patterns and no path field? [Completeness, Spec §FR-001, FR-009]
- [x] CHK003 - Are both compile targets (session, song) specified with their outputs and stored state? [Completeness, Spec §FR-002, FR-003]
- [x] CHK004 - Is the refinement keeping tool's relation to the read-only preview (same input, same result) specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Are all four transaction operations and their fields required to be documented in the schemas? [Completeness, Spec §FR-005]
- [x] CHK006 - Are export output fields (MGL text, MIDI bytes, hashes, written_to_disk) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is "the person's approval" defined precisely (author, version kind, content-hash match, branch, order)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "nothing is written without approval" scoped explicitly (main branch and files vs draft staging)? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is "locks respected" defined for each target (tracks, notes, chords, sections; lock changes by agents)? [Clarity, Spec §FR-002, FR-003]
- [x] CHK010 - Is the target-conflict rule (both or neither target) unambiguous with its error code? [Clarity, Spec §FR-012]

## Requirement Consistency

- [x] CHK011 - Is the song export's read grant consistent with the launch-grant rule of existing export tools? [Consistency, Spec §FR-006, FR-008]
- [x] CHK012 - Are new tools consistent with MG-331's rule that no MCP tool approves, merges, changes locks or writes main? [Consistency, Spec §FR-007]
- [x] CHK013 - Are per-role in-app tool subsets (MG-611) required to stay unchanged? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-002 (no content before approval, main unchanged) be measured objectively? [Measurability, Spec §SC-002]
- [x] CHK015 - Is the operations-documentation criterion (0 differences with the loader) objectively checkable? [Measurability, Spec §SC-004]
- [x] CHK016 - Is the simulated approval required to be labelled as a test in the evidence? [Acceptance, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are stale-token, read-only workspace and storage-full refusals specified with nothing stored? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Are invalid MGL, plan-declared locks and oversized results covered? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Is the hash-mismatch export refusal specified? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is behaviour defined when the approved version was later replaced on main? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Is determinism (same text, seed and base give the same revision) stated as a requirement? [NFR, Spec §NFR-001]
- [x] CHK022 - Is "no network, Qt-free core" stated for every new path? [NFR, Spec §NFR-002]
- [x] CHK023 - Are result size bounds quantified? [NFR, Spec §NFR-003]
- [x] CHK024 - Are privacy requirements (no paths, credentials or actor identity in arguments or results) stated? [Gap, Privacy]

## Dependencies, Assumptions and Evidence

- [x] CHK025 - Is the unrecorded predecessor (MG-625) documented as a divergence? [Dependency, Plan §Divergence]
- [x] CHK026 - Are regression expectations for existing MCP tools stated (SC-005) and the catalog/interop fixture update reason required? [Coverage, Spec §SC-005, FR-010]
- [x] CHK027 - Are the research references (EP-7, MCP P1-P3, register row) traceable from the spec? [Traceability, Spec §Context]

## Notes

- Items left unchecked for the lead (Round 5 agent rule). `/speckit-implement` reads checklist state but does not
  change markers.
