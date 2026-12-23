# Late Answers Checklist: A late tool answer names what was stored (MG-4285)

**Purpose**: is it written clearly which late answers are sent, which are refused, and what a refusal says about stored work?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is there a rule for each pair of tool kind (storing, reading) and moment (before the start, at the end)? [Completeness, contracts/late-answers.md]
- [ ] CHK002 Are late results and late refusals both covered? [Completeness, Spec §Story 2]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, research.md §R5]

## Requirement Clarity

- [ ] CHK004 Is "a tool that can store" defined by something a client can see? [Clarity, contracts/late-answers.md]
- [ ] CHK005 Is the exact text given for each refusal? [Clarity, contracts/late-answers.md]

## Requirement Consistency

- [ ] CHK006 Does "nothing was stored" appear only where it is certain? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK007 Does the older rule "a used-up limit answers `mcp.tool.timeout`" still hold? [Consistency, research.md §R3]

## Acceptance Criteria Quality

- [ ] CHK008 Can the stored ids be compared with an independent list? [Measurability, Spec §SC-001]
- [ ] CHK009 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..005]

## Edge Cases and Scope

- [ ] CHK010 Are a tool that fails inside and a tool that checks the clock itself covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 Are the two other refusals after storing named and left out openly? [Assumption, Spec §Edge Cases, research.md §R5]
- [ ] CHK012 Is it stated why the stored work is not undone? [Assumption, Spec §Assumptions]
