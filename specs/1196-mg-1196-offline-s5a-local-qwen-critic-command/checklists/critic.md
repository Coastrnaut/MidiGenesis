# Critic Requirements Quality Checklist: Offline S5a local-Qwen critic command

**Purpose**: Test the written requirements for byte identity, loopback and consent safety, records and hashes, failure handling and exit codes.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Byte identity

- [x] CHK001 Is the exact fact-line format (id, mark, spacing, newline) written down? [Clarity, Spec §FR-001, data-model]
- [x] CHK002 Is "the runner's facts text" tied to one shared source so byte identity is a requirement, not a hope? [Consistency, Spec §FR-002]
- [x] CHK003 Is the input to measurement (song file kind, seed) fixed so the facts are reproducible? [Clarity, Clarifications]
- [x] CHK004 Is the plan text sent to the critic defined (the file's text, not a reformatted version)? [Clarity, Clarifications]
- [x] CHK005 Is the requirement that the runner's own output stays byte-identical after the move stated? [Completeness, Spec §FR-002]

## Loopback and consent safety

- [x] CHK006 Is "loopback" defined by host names and addresses, including after name resolution and redirects? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 Is the order of checks (consent, loopback, then any connection) stated? [Completeness, contracts]
- [x] CHK008 Is the consent source named, and is it stated that there is no interactive prompt? [Clarity, Clarifications]
- [x] CHK009 Are the limits (tokens, time, cost, requests) given as numbers? [Measurability, Spec §FR-005]
- [x] CHK010 Is it stated that the refusal of `local:qwen` stays for all other commands? [Consistency, Spec §FR-009]

## Records and hashes

- [x] CHK011 Are the record file names and fields specified? [Completeness, Spec §Key Entities, data-model]
- [x] CHK012 Is it stated that the prompt is written before the request and the reply after? [Clarity, Spec §FR-006]
- [x] CHK013 Is it stated what is written when there is no reply? [Edge Case, Spec §US2 scenario 4]

## Failure handling and exit codes

- [x] CHK014 Are non-JSON and truncated replies covered, with what is kept and which code? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is "never resend, never switch provider" stated as a requirement? [Completeness, Spec §FR-007]
- [x] CHK016 Are all new codes named and required to be in the catalog? [Completeness, Spec §FR-008, contracts]
- [x] CHK017 Is the case of a song with no facts covered for both commands? [Edge Case, Spec §Edge Cases]

## Scope and dependencies

- [x] CHK018 Are research's E3 and E4 questions answered with sources, and is fault planting stated as out of scope? [Scope, Spec §Background]
- [x] CHK019 Is it stated that tests use only a loopback stand-in server and that mock results never count as real? [Assumption, Spec §FR-010, Assumptions]

## Research ruling §165 conditions (added 2026-12-11)

- [x] CHK020 Is the byte-identity reference fixed to commit 3190b5597 for both the S5a system text and the facts output on dev fixtures, with where the reference values live? [Clarity, Spec §FR-011, SC-005]
- [x] CHK021 Is the real_validation S5a request-byte check defined (what is captured, how, before and after) and stated as a byte check that never counts mock output as a result? [Completeness, Spec §FR-012, SC-006]
- [x] CHK022 Is the new-segment rule for MG-1196 builds stated, with the build identity recorded, and is the frozen bin-root/freeze worktree left untouched? [Completeness, Spec §FR-013]
- [x] CHK023 Are loopback-only local:qwen under offline-default consent, no silent remote fallback, and the Claude-path rule stated? [Safety, Spec §FR-014, Clarifications §165]

## Review notes (2026-12-11)

All 19 met after spec fixes: CHK006 and CHK007 loopback definition and check order in FR-004; CHK013 hashes.json
written with an empty reply hash when no reply; CHK016 new codes named in FR-008. The rest were met as written.

Second review (research ruling §165, 2026-12-11): CHK020-CHK023 added and met after spec fixes FR-011..FR-014 and
SC-005..SC-007. 23/23 ticked.
