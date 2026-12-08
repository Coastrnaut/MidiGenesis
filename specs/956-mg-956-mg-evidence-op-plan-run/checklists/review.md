# Review Checklist: `mg_evidence op plan/run/studio/status` (MG-956)

**Purpose**: Requirements-quality review of equivalence (rows O4, O9, inputs 5.1, rule 5.3), research conditions 5 and
10, the OK-line rule, the Qt-free and network-free tool, privacy (secret refusal, anchors) and studio-CLI test
registration
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are all four verbs' options, usage rules and refusal codes specified, by reference to studio.py and in the contract table? [Completeness, Spec §FR-001, contracts/op-cli.md]
- [x] CHK002 Is every template id of the closed table listed with its argv parts and splicing rules? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK003 Are the plan document fields and plan.json form specified? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK004 Is the run-versus-plan step comparison rule stated, including where step_unexpected_exit points? [Completeness, Spec §FR-005]
- [x] CHK005 Are all request checks made before a studio child starts listed (lookup, word placement, schema keywords, --params, --expect)? [Completeness, Spec §FR-006]

## Equivalence and Research Conditions

- [x] CHK006 Are the allowed inputs limited to development binaries, the planted runner root, test-recorded dev sessions and planted copies, with registered mode, the holdout, its backup and the sealed briefs excluded? [No-peek, Spec §FR-013]
- [x] CHK007 Is the comparison method named as mechanical, and are the code-identity fields of rule 5.3 declared (none)? [Spec §FR-013, plan.md path map]
- [x] CHK008 Is row O4's secret-argument case mapped to an acceptance scenario with a planted case? [Coverage, Spec §US3]
- [x] CHK009 Is row O9 mapped to one error case per exit code? [Coverage, Spec §US4, §SC-002]
- [x] CHK010 Does the plan class every key read from another program as required or optional with an emitter file:line citation, keeping old defaults? [Condition 10, Spec §FR-011, plan.md]
- [x] CHK011 Is every raise on the ported paths mapped to the same exit and code, including the start failure and the timeout as a declared difference? [Condition 5, Spec §FR-012, Clarifications]

## Test Rules

- [x] CHK012 Is the OK-line rule stated with one planted failing case? [Spec §FR-015]
- [x] CHK013 Is it stated that tests starting the studio host register only where that target exists? [Spec §FR-015]
- [x] CHK014 Does SC-004 name the CTest regex of the plan acceptance exactly? [Traceability, Spec §SC-004]

## Non-Functional, Privacy and Consistency

- [x] CHK015 Are the Qt-free and network-free constraints and the launch-helper-only rule stated? [Spec §FR-010]
- [x] CHK016 Are the secret-like refusal timing (before any child), the message (position only) and the record contents (no value) specified? [Privacy, Spec §FR-008, Clarifications]
- [x] CHK017 Is the no-home-path rule stated through the anchors, including the interpreter? [Privacy, Spec §FR-009, Edge Cases]
- [x] CHK018 Do the clarifications (no envelope, op secret check, interpreter, repo root) agree with the FRs and the contract? [Consistency, Clarifications, §FR-002, §FR-008]
- [x] CHK019 Are exit codes consistent between FR-002, the edge cases and the contract table? [Consistency]
- [x] CHK020 Is it stated that studio.py stays unchanged as the oracle? [Spec §FR-014]

## Notes

- Mark items `[x]` only after review confirms the requirement-quality criterion is satisfied.
