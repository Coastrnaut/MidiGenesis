# Research-only Requirements Checklist: MG-650 Claims-code alignment

**Purpose**: Unit tests for the requirements of MG-650 (research-only domain set: completeness, clarity, existence,
traceability, no product change beyond test registration)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md) | [contract](../contracts/claims-docs-checks.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate. Out of scope per preamble P2.

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [ ] CHK001 Does every one of the four audited statements (N5, N6, N8, item 5) have both a corrected-text requirement and a check requirement? [Completeness, Spec §FR-001..FR-010]
- [ ] CHK002 Does each of the four user stories have Given/When/Then scenarios that include at least one negative (planted) case? [Completeness, Spec §User Scenarios]
- [ ] CHK003 Are the planted negative cases enumerated per check with a minimum count? [Completeness, Spec §SC-002, Plan §Design]
- [ ] CHK004 Is the README "not done" table row (README.md:63) covered by a requirement, not only the status paragraph? [Completeness, Spec §FR-004]
- [ ] CHK005 Is the evidence file content (command, exit code, log sha256, revision) specified? [Completeness, Spec §FR-012]
- [ ] CHK006 Are the exit-code semantics of the checks (pass, check failure, usage error) specified? [Completeness, Contract]

## Requirement Clarity

- [ ] CHK007 Is "the active round" defined unambiguously in terms of the ledger structure? [Clarity, Spec §Assumptions, Plan §(1)]
- [ ] CHK008 Is "record count" defined (all ledger feature records, regardless of state)? [Clarity, Spec §Assumptions]
- [ ] CHK009 Is "same build" defined with its dimensions (compiler version, flags, floating-point mode)? [Clarity, Spec §FR-007]
- [ ] CHK010 Are the three trigger policy classes (never, always, after acceptance) defined, with how each is derived from the policy source? [Clarity, Spec §FR-006, Plan §(2)]
- [ ] CHK011 Are the soft-range thresholds the amendment must state named with their values and source? [Clarity, Spec §US4, Plan §(4)]
- [ ] CHK012 Is the README wording the loopback check expects given verbatim (phrases per trigger)? [Clarity, Plan §(2)]

## Requirement Consistency

- [ ] CHK013 Is the amendment location consistent across Clarifications, FR-009, FR-010 and the plan (amendments/001.md, spec.md byte-identical)? [Consistency, Spec §Clarifications, §FR-009]
- [ ] CHK014 Do the success criteria planted-case minimums agree with the planted cases listed in the plan? [Consistency, Spec §SC-002, Plan §Design]
- [ ] CHK015 Are the CTest names identical in spec, plan, contract and the R6-247 prompt? [Consistency]
- [ ] CHK016 Does the "historical mentions never fail" edge case agree with the breakdown comparison in the plan? [Consistency, Spec §Edge Cases, Plan §(1)]

## Existence

- [ ] CHK017 Does every named source file the checks read exist on the branch base (ledger, README, engines guide, local_detect.cpp, song.h, src/generators, spec 215)? [Existence, Plan §Technical Context]
- [ ] CHK018 Is every new file this feature creates (script, cmake include, fixtures, amendment, evidence) listed in the plan's structure? [Existence, Plan §Project Structure]
- [ ] CHK019 Do the referenced documents for cross-compiler results (E01 in experiments-r6.md, mismatch item 16 in paper-code-mismatches.md) exist? [Existence, Spec §FR-007, Research §R3]
- [ ] CHK020 Is every diagnostic code (RS, LW, ED, SA, SELFTEST) defined in one place? [Existence, Contract]

## Traceability

- [ ] CHK021 Is every acceptance scenario traceable to one named CTest? [Traceability, Spec §User Scenarios]
- [ ] CHK022 Is every acceptance item of the R6-247 plan entry traceable to an FR and an evidence file? [Traceability, Spec §FR-012]
- [ ] CHK023 Is the feature traced to its inventory rows (gap G13, paper reasons C16-R1, C20-R1, C10-R1) and the RP-168 audit rows? [Traceability, Spec §Input, §Background]
- [ ] CHK024 Is the ledger relationship stated (no ledger write here; the lead records MG-650 and references the amendment in the notes)? [Traceability, Plan §Assumptions]

## Constraints and Scope

- [ ] CHK025 Is it explicit that no product source, C++ or build-target change is made, only test registration? [Constraints, Spec §FR-011]
- [ ] CHK026 Are offline-only, 0 USD and no provider contact stated as requirements? [Constraints, Spec §FR-013]
- [ ] CHK027 Is the docs/lab/paper/ exclusion stated? [Scope, Spec §FR-014]
- [ ] CHK028 Is the check runtime bound quantified? [Measurability, Spec §SC-005]
- [ ] CHK029 Is the expected failure after a later round activation (MG-644) documented as intended, with who updates the README? [Edge Case, Spec §Edge Cases, Plan §Known issues]
- [ ] CHK030 Is the behaviour defined when the policy source changes shape so that a trigger cannot be classified? [Edge Case, Plan §(2)]

## Notes

- Items are evaluated in step 4.1 (checklist review) before `/speckit-tasks`.
