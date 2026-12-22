# Spend Stream Checklist: One spend stream per concurrent paid lane (MG-1334)

**Purpose**: Unit tests for the requirements of stream creation, isolation (ledger, lock, cap, key), preflight refusals,
run lock, old route, operator-only paid runs, safety and privacy
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 Are all four isolated parts of a stream (ledger, cap file, run lock, key label) named in one requirement? [Completeness, Spec §FR-003]
- [ ] CHK002 Are the contents of a new stream (record fields, cap file contents, empty ledger with its cap) specified? [Completeness, Spec §FR-001, Key Entities]
- [ ] CHK003 Is every creation refusal listed with what is written (nothing)? [Completeness, Spec §FR-002]
- [ ] CHK004 Are all preflight stream refusals listed with their codes? [Completeness, Spec §FR-006]
- [ ] CHK005 Are run lock requirements given for both `run` and `run-all`, including how run-all's entries run? [Completeness, Spec §FR-007, FR-011]
- [ ] CHK006 Does the spec state which part is operator-run and never done by an agent? [Completeness, Spec §Background]

## Requirement Clarity

- [ ] CHK007 Is "streams folder" (the set over which keys are fenced) defined? [Clarity, Spec §Clarifications, Key Entities]
- [ ] CHK008 Is the valid lane name format quantified? [Clarity, Spec §Edge Cases]
- [ ] CHK009 Is how a profile names its stream specified, and how the stream folder is found? [Clarity, Spec §Clarifications]
- [ ] CHK010 Is "the lock is held for the whole run" bounded by a start and end point? [Clarity, Spec §FR-007]
- [ ] CHK011 Is the cap comparison defined (profile cap vs cap file, strictly above refuses)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK012 Do the refusal codes agree between user stories, FRs, the data model and the contract? [Consistency, Spec §US2, FR-006, data-model.md, contracts/spend-stream.md]
- [ ] CHK013 Is the cap rule (written once, no raise) the same in Edge Cases, Key Entities and Clarifications? [Consistency]
- [ ] CHK014 Does the old route (FR-008) agree with SC-005 and US2 scenario 5? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK015 Is the AC-1 planted failure (two streams writing one shared ledger) a measurable criterion? [Acceptance Criteria, Spec §SC-002]
- [ ] CHK016 Can lock independence between streams be verified without a second process or a live run? [Measurability, Spec §SC-004, US3]
- [ ] CHK017 Is the test name for AC-1 stated? [Traceability, plan.md]

## Scenario and Edge Case Coverage

- [ ] CHK018 Are damaged or missing stream files covered (refused, not repaired)? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is lock creation failure covered (refused, never unlocked)? [Edge Case, Spec §FR-007]
- [ ] CHK020 Is a crash while holding the lock covered, with the ledger's uncertain-request rule kept? [Recovery, Spec §Edge Cases]
- [ ] CHK021 Is a stream inside a sealed folder covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Is the run-all entry started while the lock is free covered? [Edge Case, Spec §FR-011]

## Safety, Privacy and Spend Rules

- [ ] CHK023 Does the spec keep reservation before send, no automatic resend and no silent provider or key switch? [Spend rules, Spec §FR-009]
- [ ] CHK024 Is it stated that only key labels are stored and secret-like values are refused? [Privacy, Spec §Edge Cases, FR-002]
- [ ] CHK025 Is zero outbound connection in tests, and mocks never counting as real models, stated? [Safety, Spec §FR-010]
- [ ] CHK026 Is it stated that the tooling authorizes no spend (the cap file records approval, it does not grant it)? [Spend rules, Spec §FR-009, plan.md]

## Dependencies and Assumptions

- [ ] CHK027 Is the scope bounded to registered evidence lanes, with studio and factory routes excluded? [Assumption, Spec §Assumptions]
- [ ] CHK028 Is the song-kind and lock-coverage question answered for this feature (guard/lock id rule)? [Assumption, Spec §Assumptions]
- [ ] CHK029 Are shared files with sibling ids named? [Dependency, plan.md Shared with]
