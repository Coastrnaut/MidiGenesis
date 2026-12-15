# Review Checklist: chart_patch and the repair loop (MG-3596)

**Purpose**: requirements quality for safety, scope and error-key definitions, and consistency of spec, plan, contract
and tasks
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Safety

- [ ] CHK001 Are all parts of the immutable input (base revision, source hash, block hash) named with a refusal code for each mismatch? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is "only a person applies" stated for every surface, including the repair loop and MCP? [Consistency, Spec §FR-009, §FR-012]
- [ ] CHK003 Is "never resend" defined for every dispatch status the transport can return (ok, uncertain, failed, cancelled)? [Coverage, Spec §FR-011]
- [ ] CHK004 Is it stated that the loop never switches to another transport or provider on failure (no silent fallback)? [Gap, Spec §FR-011]
- [ ] CHK005 Are the values kept in candidate parameters limited so no prompt, reply text or credential is stored? [Completeness, Spec §FR-008]

## Scope comparison and error keys

- [ ] CHK006 Is "inside the scope ticks" defined for notes and controls that start in scope but end outside it? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the lane table compared with the same fields in spec and plan? [Consistency, Spec §FR-004, Plan decision 4]
- [ ] CHK008 Is the error location key defined for every finding kind (inside the block, outside it, song level), and for a result with more than one replaced block? [Clarity, Spec Clarifications]
- [ ] CHK009 Is a result that does not build mapped to one stated refusal? [Edge Case, Spec Edge Cases, Contract]

## Repair loop

- [ ] CHK010 Is it defined how the second attempt relates to the first (one block per patch versus a candidate that differs from the head in two blocks) and what staging checks apply to it? [Conflict, Spec §FR-010, §FR-011, Plan decision 10]
- [ ] CHK011 Is Apply defined for a repair candidate that replaced two blocks? [Gap, Spec §FR-009]
- [ ] CHK012 Is the reply size limit quantified? [Clarity, Spec Edge Cases]
- [ ] CHK013 Is the content of "the song's lane table" in the request defined? [Clarity, Spec §FR-010]
- [ ] CHK014 Is a definite dispatch failure (known not delivered) given its own outcome? [Gap, Data model]

## Consistency and traceability

- [ ] CHK015 Does every refusal code of the spec appear in the contract, and every FR in at least one task? [Traceability]
- [ ] CHK016 Is the candidate source (ai_verb or tool) defined per surface in the same way in spec and contract? [Consistency, Spec §FR-008]
