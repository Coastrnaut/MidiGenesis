# Build Requirements Quality Checklist: Reference theory checkers (MG-728)

**Purpose**: Validate that the build, test-registration, freezing and clean-room requirements are complete, clear and
testable before tasks are generated.
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation
is complete. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all three named CTests defined with their command mode and the exact OK line each prints? [Completeness, Spec §FR-007..FR-009, contracts/reference-cli.md]
- [x] CHK002 Is every rule of the definitions (nine rules plus the key procedure) named as in scope? [Completeness, Spec §FR-001]
- [x] CHK003 Are the files outside the reference directory that this feature changes (test registration, allowlist, pins manifest, line-ending attributes, protocol) listed? [Completeness, Plan §Project Structure]
- [x] CHK004 Are the protocol's required contents (author, date, sources read, files not read, reading decisions, frozen list) enumerated? [Completeness, Spec §US3-AS4, Plan §Design]
- [x] CHK005 Is the not-applicable reporting (reasons and level) specified, given the finding schema has no field for it? [Gap, Spec §FR-003, contracts/reference-cli.md]

## Requirement Clarity

- [x] CHK006 Is "passes the development split labels" defined per label kind (rule, worked example, key, contradiction) with an explicit matching rule? [Clarity, Spec §US2, contracts/reference-cli.md]
- [x] CHK007 Is the frozen-list format (line form, set hash definition, excluded caches) stated precisely enough to reimplement? [Clarity, data-model.md, Plan §Design]
- [x] CHK008 Is the default key profile for scoring stated, and is the unverified `as` profile kept out of published results? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK009 Is "reads product code" made detectable by a named, testable scan with a stated forbidden-path list? [Clarity, Spec §US3-AS3, §FR-005]

## Requirement Consistency

- [x] CHK010 Are the test names identical across the plan entry, spec, plan, contract and the CTest command in SC-005? [Consistency, Spec §SC-005]
- [x] CHK011 Is the "no C++ or CMake" boundary of the prompts reconciled with the allowlist entry and test registration the plan adds? [Conflict, Plan §Technical Context, research.md R6]
- [x] CHK012 Do the exit codes of the `check` command follow the project's documented table (0, 2, 3, 5)? [Consistency, contracts/reference-cli.md]

## Acceptance Criteria Quality

- [x] CHK013 Are success criteria quantified (counts of examples, passages, planted defects, tests)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK014 Is the evidence of the run (test logs) named, so the gate can cite it? [Gap, Plan §Summary]

## Scenario and Edge Case Coverage

- [x] CHK015 Are failure scenarios for the frozen check (changed byte, added file, removed file, planted forbidden path) each required? [Coverage, Spec §US3-AS2, §FR-009]
- [x] CHK016 Are malformed input, empty passage, flat distribution, ties, unknown chord and crossed pair addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the behaviour defined when the reference disagrees with a label (definitions decide; defect reported, not patched)? [Exception Flow, Spec §Assumptions]

## Non-Functional Requirements

- [x] CHK018 Are runtime bounds stated for each mode so CTest timeouts are justified? [Non-Functional, Plan §Technical Context]
- [x] CHK019 Are offline, zero-connection, no-write-to-repository and determinism requirements stated? [Non-Functional, Spec §FR-006, §FR-010]
- [x] CHK020 Is line-ending stability of the frozen files required so hashes hold on every checkout? [Gap, Plan §Design]

## Dependencies and Assumptions

- [x] CHK021 Are the dependencies MG-725 (fixtures, definitions), MG-651 (pins manifest) and MG-652 named with what is used from each? [Dependency, Gap]
- [x] CHK022 Is the later-change rule (new MG id, never a reopen) stated? [Assumption, Spec §FR-011]

## Red-team fold-in (research blind red team, 2026-12-05)

- [x] CHK023 Is a blind-first procedure required, with the blind version's hash and per-rule counts recorded before any label-driven change? [Completeness, Spec §FR-008a]
- [x] CHK024 Is the pass condition free of contradiction with "label defects are reported, not patched" (0 unadjudicated mismatches, known-defects list by id)? [Consistency, Spec §FR-008, §SC-002]
- [x] CHK025 Is independence required in both directions (successors never open the reference; the author writes no successor)? [Coverage, Spec §FR-005, contracts/reference-cli.md]
- [x] CHK026 Are the reading decisions the definitions leave open pinned in the spec before the freeze? [Clarity, Spec §Reading decisions]
- [x] CHK027 Is every red-team finding either folded in or listed as deferred with a reason? [Traceability, Spec §Red-team fold-in]

## Notes

- Items are evaluated right after generation (CLAUDE.md lesson 2026-12-03); unmet items are fixed in spec or plan
  before they are ticked.
