# Review Checklist: Operator transcript (MG-957)

**Purpose**: Requirements-quality review of byte identity of the session files, the tamper verdicts (row O4), inputs 5.1, rule 5.3, privacy and the OK-line rule
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Are the canonical record form, the seq rule, the prev_sha256 of the header and the sha256 rule specified exactly? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all header, child, verdict and rejected record fields listed? [Completeness, Spec §FR-002..FR-004, data-model.md]
- [ ] CHK003 Is every session file named with its byte form, including the platform line end of text-mode files? [Completeness, Spec §FR-005, research.md R1]
- [ ] CHK004 Is the rule for which scratch files count as a child's output files defined? [Clarity, Spec §FR-003, research.md R2]
- [ ] CHK005 Is the order of placed inputs defined when several files are placed at once? [Clarity, Clarifications]

## Equivalence

- [ ] CHK006 Are "synthetic sessions" and "dev sessions" defined so the test set is unambiguous? [Clarity, Clarifications, Spec §US1]
- [ ] CHK007 Are the four tamper cases each mapped to an acceptance scenario with the compared fields (outcome, reason, line)? [Coverage, Spec §US2, §SC-003]
- [ ] CHK008 Are the allowed inputs limited per checklist 5.1 and the code-identity fields declared (none)? [No-peek, Spec §FR-008]
- [ ] CHK009 Is the wrapper version decision stated with its consequence for byte identity? [Assumption, Clarifications]

## Privacy and Edge Cases

- [ ] CHK010 Is it stated that no model text, credential or home-directory path is written to any session file? [Privacy, Spec §FR-007]
- [ ] CHK011 Are secret-like refusals specified to keep only verb, code and position, with nothing in rejected.jsonl? [Privacy, Edge Cases]
- [ ] CHK012 Are refusals without a session, with an invalid name, or on a missing session specified to record nothing? [Edge Case]
- [ ] CHK013 Is the record of a timed-out child specified? [Edge Case, MG-956 Clarifications]
- [ ] CHK014 Are version 0 transcripts and a missing chain head covered? [Edge Case]

## Test Rules and Consistency

- [ ] CHK015 Is the OK-line rule stated with a planted failing case? [Spec §FR-009]
- [ ] CHK016 Does SC-004 name the CTest regex of the plan acceptance exactly? [Traceability, Spec §SC-004]
- [ ] CHK017 Is `op verify` specified to reuse the MG-908 verifier, consistent with the plan? [Consistency, Spec §FR-006, plan.md]

## Notes

- Mark items `[x]` only after review confirms the requirement-quality criterion is satisfied.
