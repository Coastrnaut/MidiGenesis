# Critic Requirements Quality Checklist: Offline S5a local-Qwen critic command

**Purpose**: Test the written requirements for byte identity, loopback and consent safety, records and hashes, failure handling and exit codes.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Byte identity

- [ ] CHK001 Is the exact fact-line format (id, mark, spacing, newline) written down? [Clarity, Spec §FR-001, data-model]
- [ ] CHK002 Is "the runner's facts text" tied to one shared source so byte identity is a requirement, not a hope? [Consistency, Spec §FR-002]
- [ ] CHK003 Is the input to measurement (song file kind, seed) fixed so the facts are reproducible? [Clarity, Clarifications]
- [ ] CHK004 Is the plan text sent to the critic defined (the file's text, not a reformatted version)? [Clarity, Clarifications]
- [ ] CHK005 Is the requirement that the runner's own output stays byte-identical after the move stated? [Completeness, Spec §FR-002]

## Loopback and consent safety

- [ ] CHK006 Is "loopback" defined by host names and addresses, including after name resolution and redirects? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK007 Is the order of checks (consent, loopback, then any connection) stated? [Completeness, contracts]
- [ ] CHK008 Is the consent source named, and is it stated that there is no interactive prompt? [Clarity, Clarifications]
- [ ] CHK009 Are the limits (tokens, time, cost, requests) given as numbers? [Measurability, Spec §FR-005]
- [ ] CHK010 Is it stated that the refusal of `local:qwen` stays for all other commands? [Consistency, Spec §FR-009]

## Records and hashes

- [ ] CHK011 Are the record file names and fields specified? [Completeness, Spec §Key Entities, data-model]
- [ ] CHK012 Is it stated that the prompt is written before the request and the reply after? [Clarity, Spec §FR-006]
- [ ] CHK013 Is it stated what is written when there is no reply? [Edge Case, Spec §US2 scenario 4]

## Failure handling and exit codes

- [ ] CHK014 Are non-JSON and truncated replies covered, with what is kept and which code? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is "never resend, never switch provider" stated as a requirement? [Completeness, Spec §FR-007]
- [ ] CHK016 Are all new codes named and required to be in the catalog? [Completeness, Spec §FR-008, contracts]
- [ ] CHK017 Is the case of a song with no facts covered for both commands? [Edge Case, Spec §Edge Cases]

## Scope and dependencies

- [ ] CHK018 Are research's E3 and E4 questions answered with sources, and is fault planting stated as out of scope? [Scope, Spec §Background]
- [ ] CHK019 Is it stated that tests use only a loopback stand-in server and that mock results never count as real? [Assumption, Spec §FR-010, Assumptions]
