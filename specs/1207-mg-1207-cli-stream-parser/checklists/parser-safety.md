# Parser Safety Checklist: MG-1207 CLI stream-json parser

**Purpose**: Requirements-quality review of the parser's void rules, failure mapping, usage and privacy rules
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are all five void rules (tools, plugins, mcp_servers, hook_event, no_init) each defined with the exact condition that triggers them? [Completeness, Spec §FR-003]
- [x] CHK002 Is every result subtype and the missing-result case mapped to one failure code and kind? [Completeness, Spec §FR-008]
- [x] CHK003 Are the CLI record fields listed completely enough to build the per-cell record of amendment v2 section 4? [Completeness, Spec §FR-011]
- [x] CHK004 Is the auth-source rule defined, including which value is allowed? [Completeness, Spec §FR-004]
- [x] CHK005 Does the spec define where tool calls come from when several assistant messages hold them? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 Is the failure precedence stated when several rules apply to one stream? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "hook event" defined in terms of event type and subtype names? [Clarity, Spec §FR-003]
- [x] CHK008 Is the usage-limit text match given as exact phrases and case rule? [Clarity, Spec §Assumptions]
- [x] CHK009 Is the usage preference order (modelUsage, result usage, assistant sum) stated with the not-reported case? [Clarity, Spec §FR-009]
- [x] CHK010 Is the stop-reason fallback order and the inferred flag defined? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK011 Are failure codes the same in the spec, the contract and the data model? [Consistency, Contract]
- [x] CHK012 Is the cost field consistently an estimate that is never booked or used as a stop rule (owner Q3)? [Consistency, Spec §Owner rulings]
- [x] CHK013 Is the model-swap rule consistent with auxiliary models in modelUsage not failing the cell? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK014 Are truncated, empty and malformed streams each covered with a defined outcome? [Coverage, Spec §US3]
- [x] CHK015 Is the uncertain outcome defined as never resent automatically? [Coverage, Spec §US3]
- [x] CHK016 Are unknown event types, blank lines and trailing CR defined? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the oversized-stream limit stated with a number? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is the case of more than one result event defined? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, evidence)

- [x] CHK019 Does the spec forbid malformed-line text, thinking text and credentials in results and records (owner Q6)? [Privacy, Spec §SC-003]
- [x] CHK020 Is the CLI version required on every record (owner Q5) and the mock flag carried? [Evidence, Spec §FR-010, §FR-011]
- [x] CHK021 Is the performance target measurable (size and time)? [Measurability, Spec §SC-004]
- [x] CHK022 Is the parser required to be Qt-free and side-effect free? [Constraint, Spec §FR-012]

## Notes

- Review 2026-12-11: CHK003 fixed (FR-011 names the fields MG-1208 adds), CHK006 fixed (FR-013 precedence), CHK008
  fixed (Assumptions match the clarification); all other items met as written. 22/22.

- `/speckit-implement` reads these markers; it does not change them.
