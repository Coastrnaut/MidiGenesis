# Late Answers Checklist: A late tool answer names what was stored (MG-4285)

**Purpose**: is it written clearly which late answers are sent, which are refused, and what a refusal says about stored work?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is there a rule for each pair of tool kind (storing, reading) and moment (before the start, at the end)? [Completeness, contracts/late-answers.md] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch)
- [x] CHK002 Are late results and late refusals both covered? [Completeness, Spec §Story 2] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, research.md §R5] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch)

## Requirement Clarity

- [x] CHK004 Is "a tool that can store" defined by something a client can see? [Clarity, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK005 Is the exact text given for each refusal? [Clarity, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Consistency

- [ ] CHK006 Does "nothing was stored" appear only where it is certain? [Consistency, Spec §FR-002, §FR-004] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch)
- [x] CHK007 Does the older rule "a used-up limit answers `mcp.tool.timeout`" still hold? [Consistency, research.md §R3] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Acceptance Criteria Quality

- [x] CHK008 Can the stored ids be compared with an independent list? [Measurability, Spec §SC-001] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK009 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..010] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Edge Cases and Scope

- [x] CHK010 Are a tool that fails inside and a tool that checks the clock itself covered? [Coverage, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK011 Are the other ways to lose an answer after storing listed, each with its rule? [Coverage, Spec §Story 4, §FR-006..009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK012 Is it stated why the stored work is not undone? [Assumption, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## The wider part: every way to lose an answer (2026-12-23)

- [ ] CHK013 Is every tool that stores in the table, with what it stores and what could hide it? [Completeness, Spec §Every tool that stores] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch)
- [x] CHK014 Is each way to lose an answer after storing named with the exact text of its refusal? [Completeness, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] CHK015 Is it defined how each kind of stored thing is named, so that a client can find it again? [Clarity, Spec §FR-010, contracts/late-answers.md] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch)
- [x] CHK016 Is it stated when "retry" may be said, and does no text of the contract break this rule? [Consistency, Spec §FR-006, §SC-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK017 Are "nothing was stored" and "it is not known" told apart? [Clarity, Spec §FR-007] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK018 Are refusals after storing separated from refusals that stored nothing and stay unchanged? [Consistency, Spec §FR-008, §FR-009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK019 Is the case of another person's change at the same moment covered? [Coverage, Spec §Edge Cases, research.md §R7] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK020 Is it explained why opening a project counts as reading? [Assumption, Spec §Every tool that stores, research.md §R8] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
