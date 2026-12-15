# Review Checklist: chart_patch and the repair loop (MG-3596)

**Purpose**: requirements quality for safety, scope and error-key definitions, and consistency of spec, plan, contract
and tasks
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Safety

- [x] CHK001 Are all parts of the immutable input (base revision, source hash, block hash) named with a refusal code for each mismatch? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is "only a person applies" stated for every surface, including the repair loop and MCP? [Consistency, Spec §FR-009, §FR-012]
- [x] CHK003 Is "never resend" defined for every dispatch status the transport can return (ok, uncertain, failed, cancelled)? [Coverage, Spec §FR-011]
- [x] CHK004 Is it stated that the loop never switches to another transport or provider on failure (no silent fallback)? [Gap, Spec §FR-011]
- [x] CHK005 Are the values kept in candidate parameters limited so no prompt, reply text or credential is stored? [Completeness, Spec §FR-008]

## Scope comparison and error keys

- [x] CHK006 Is "inside the scope ticks" defined for notes and controls that start in scope but end outside it? [Clarity, Spec §FR-004]
- [x] CHK007 Is the lane table compared with the same fields in spec and plan? [Consistency, Spec §FR-004, Plan decision 4]
- [x] CHK008 Is the error location key defined for every finding kind (inside the block, outside it, song level), and for a result with more than one replaced block? [Clarity, Spec Clarifications]
- [x] CHK009 Is a result that does not build mapped to one stated refusal? [Edge Case, Spec Edge Cases, Contract]

## Repair loop

- [x] CHK010 Is it defined how the second attempt relates to the first (one block per patch versus a candidate that differs from the head in two blocks) and what staging checks apply to it? [Conflict, Spec §FR-010, §FR-011, Plan decision 10]
- [x] CHK011 Is Apply defined for a repair candidate that replaced two blocks? [Gap, Spec §FR-009]
- [x] CHK012 Is the reply size limit quantified? [Clarity, Spec Edge Cases]
- [x] CHK013 Is the content of "the song's lane table" in the request defined? [Clarity, Spec §FR-010]
- [x] CHK014 Is a definite dispatch failure (known not delivered) given its own outcome? [Gap, Data model]

## Consistency and traceability

- [x] CHK015 Does every refusal code of the spec appear in the contract, and every FR in at least one task? [Traceability]
- [x] CHK016 Is the candidate source (ai_verb or tool) defined per surface in the same way in spec and contract? [Consistency, Spec §FR-008]

## Notes (review 2026-12-14, lead's agent)

Every item was evaluated against spec, plan, data model, contract and tasks. Items that failed at first and were fixed
before ticking:
- CHK003, CHK004 and CHK014: a definite failure had no outcome. FR-011 and Story 4 scenario 8 now give `failed`, no
  resend, no transport switch and no silent fallback.
- CHK005 and CHK016: FR-008 now lists the stored parameters and the source per surface. The contract matches.
- CHK006: Clarifications say the start tick decides, and FR-004 uses it.
- CHK007: FR-004's lane table now includes roles, and key, key changes and chords, as in plan decision 4.
- CHK008, CHK010 and CHK011: the working-text rule for two-block repair candidates, error keys per block, and Apply for
  them (FR-009, plan decisions 9-10).
- CHK012 and CHK013: the 64 KiB default reply limit and the lane table fields (id, name, channel) are in FR-010.
- CHK015: `chart.patch.source_stale` and `chart.patch.request` added to the spec's edge cases. The contract lists every
  code. FR-001..FR-013 map to T002-T014.

Result: 16 of 16 checked.
