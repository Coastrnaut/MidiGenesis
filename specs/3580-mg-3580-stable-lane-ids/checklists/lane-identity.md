# Lane Identity Checklist: Stable lane IDs

**Purpose**: Unit tests for the requirements of MG-3580 (lane lookup, ambiguity, lock text)
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met, not that code is done. Reviewed by the feature agent against spec.md, plan.md and contracts/lane-reference.md (lead's rule: review before analyze).

## Requirement Completeness

- [x] CHK001 Are all MCP tools that pick a track by name listed, with the source location they were found at? [Completeness, Spec §What exists today, §FR-004]
- [x] CHK002 Is the exact form of an ID reference (`id:<n>`, digits, no sign, no leading zero) specified? [Completeness, Contract, Spec §Edge Cases]
- [x] CHK003 Are the diagnostic codes for ambiguity and for unknown references named for every affected tool? [Completeness, Spec §FR-004]
- [x] CHK004 Is the content of the ambiguity message (every match, in stored order, with its ID) specified? [Completeness, Spec §FR-002, Contract]

## Requirement Clarity

- [x] CHK005 Is "usable ID" defined (non-zero, held by one track)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is precedence between a literal name `id:3` and the ID reference stated? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK007 Is "where the name alone does not identify the lane" made concrete (shared name in the song before the change, or empty name)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 Is the evolve.search behaviour for `id:<n>` consistent with the song plan knowing tracks only by name? [Consistency, Spec §FR-004a]
- [x] CHK009 Is FR-005 consistent with FR-006 (unique names keep the MG-3558 wording)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001..SC-003 be checked by counting tool answers and searching refusal texts, without judgement? [Measurability, Spec §Success Criteria]
- [x] CHK011 Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK012 Are the unknown-reference and damaged-song (repeated ID) cases covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the behaviour of an unknown evolve gene track stated (unchanged)? [Coverage, Spec §FR-004a]
- [x] CHK014 Is the treatment of many matches (32 tracks) and output length limits stated? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK015 Is the dependency on the shared MCP catalogue (no schema change, follow-up to the lead) documented? [Dependency, Spec §FR-007, Research]
- [x] CHK016 Is it stated that tests are written, not run, under the build-1000 rules? [Assumption, Spec §Assumptions]
