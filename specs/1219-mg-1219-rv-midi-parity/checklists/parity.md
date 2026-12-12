# Parity Requirements Checklist: real_validation CLI MIDI parity

**Purpose**: Requirements-quality review of byte identity, arm separation, index stability, compared fields, keep-copy and the mock evidence boundary
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done. Reviewed by the slot agent under the autonomous-run rule (CLAUDE.md), each item against spec, plan and contracts.

## Byte identity

- [x] CHK001 Are the files whose bytes must be identical named exhaustively (`.mid`, `.mgl`, `.mgproj`)? [Completeness, Spec §FR-003, §SC-001]
- [x] CHK002 Is the precondition "the same answers" defined so that identity is testable (one scripted mock feeding both backends)? [Clarity, Spec §Assumptions, research.md]

## Arm separation and index stability

- [x] CHK003 Is the CLI arm name stated exactly (`<provider>-cli`, in practice `claude-cli`) with the provider restriction explained? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK004 Is it explicit that the index keeps nine columns and no new version, with the reason and the divergence from the gap analysis recorded? [Consistency, Spec §FR-002, §Assumptions D-1219-1]
- [x] CHK005 Is the exact command-column change for CLI rows stated, and is "API rows unchanged" stated? [Clarity, Spec §FR-002, §SC-003]

## Compared fields

- [x] CHK006 Are the fullsong outcome fields compared listed, and the excluded fields (times, revision ids, wire/cost) named with a reason? [Clarity, Spec §FR-006, §Clarifications]
- [x] CHK007 Are the new result fields (`final.song_sha256`, `final.plan_sha256`) defined, including their absence when no song was kept? [Completeness, Spec §FR-004, §Edge Cases, data-model.md]
- [x] CHK008 Is the plan_only variant's exclusion from the parity test stated with a reason? [Coverage, Spec §Clarifications]

## Keep-copy

- [x] CHK009 Is the keep-copy expectation for CLI songs stated (verified, columns unchanged, cost 0.000000)? [Completeness, Spec §FR-005, §US3, §Edge Cases]

## Mock evidence boundary

- [x] CHK010 Is it stated that the parity runs are mock and never evidence, and that the real `claude` program is never started? [Completeness, Spec §FR-007, §Edge Cases]
- [x] CHK011 Is the parity claim bounded as a plumbing proof rather than a model comparison? [Clarity, Spec §Edge Cases]

## Consistency

- [x] CHK012 Do the contract table, data model and FR-001..FR-006 agree on arm, command text and result fields? [Consistency, contracts/parity.md, data-model.md]
