# Late Answers Checklist: A late tool answer names what was stored (MG-4285)

**Purpose**: is it written clearly which late answers are sent, which are refused, and what a refusal says about stored work?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is there a rule for each pair of tool kind (storing, reading) and moment (before the start, at the end)? [Completeness, contracts/late-answers.md] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): contracts/late-answers.md:8-14 has a row for reading and storing tools, each before the start and at the end; src/mcp/tool_registry.cpp:377 and :395 do the same.
- [x] CHK002 Are late results and late refusals both covered? [Completeness, Spec §Story 2] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, docs/mcp/README.md, research.md §R5] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): research.md R5 names docs/mcp/README.md, and all four places say it now: 717-723 (Calls), 963-964 (evolve.search), 1083-1090 (order of checks), 1101 (time bound).

## Requirement Clarity

- [x] CHK004 Is "a tool that can store" defined by something a client can see? [Clarity, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK005 Is the exact text given for each refusal? [Clarity, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Consistency

- [x] CHK006 Does "nothing was stored" appear only where it is certain, also after comparing what is stored? [Consistency, Spec §FR-002, §FR-004, §FR-007, §Assumptions] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): It stands only where the tool did not run (FR-002), where nothing was accepted (FR-004) and after a comparison that found no difference (FR-007); when the comparison is not possible the words are "not known" (spec.md:167-168, 193-194).
- [x] CHK007 Does the older rule "a used-up limit answers `mcp.tool.timeout`" still hold? [Consistency, research.md §R3] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Acceptance Criteria Quality

- [x] CHK008 Can the stored ids be compared with an independent list? [Measurability, Spec §SC-001] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK009 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..010] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Edge Cases and Scope

- [x] CHK010 Are a tool that fails inside and a tool that checks the clock itself covered? [Coverage, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK011 Are the other ways to lose an answer after storing listed, each with its rule? [Coverage, Spec §Story 4, §FR-006..009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK012 Is it stated why the stored work is not undone? [Assumption, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## The wider part: every way to lose an answer (2026-12-23)

- [ ] CHK013 Is every tool that stores in the table, with what it stores and what could hide it? [Completeness, Spec §Every tool that stores] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; also product fault 1 (chart.patch) -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the column "Lost" had R only at chart.patch, while song.propose, song.compose_draft, mgl.compile_candidate (song) and the merge write to the same store (workbench_bridge.cpp saveCandidate, store.cpp:1080); the five tools are now named below the table as not done, owned by MG-4300 (lead 2026-12-23); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 306): repaired with its sentence (lead decision 2: FR-008 and the code hold, "not done" goes); open until a reader has seen the repair
- [x] CHK014 Is each way to lose an answer after storing named with the exact text of its refusal? [Completeness, contracts/late-answers.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK015 Is it defined how each kind of stored thing is named, a patch kept by `chart.patch` included, so that a client can find it again? [Clarity, Spec §FR-010, contracts/late-answers.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-010 spec.md:173-174 and contracts/late-answers.md:40-41 give the form for each kind; a patch is `kept candidate ID`, and docs/mcp/README.md:722-723 says where it is found.
- [x] CHK016 Is it stated when "retry" may be said, and does no text of the contract break this rule? [Consistency, Spec §FR-006, §SC-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK017 Are "nothing was stored" and "it is not known" told apart? [Clarity, Spec §FR-007] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK018 Are refusals after storing separated from refusals that stored nothing and stay unchanged? [Consistency, Spec §FR-008, §FR-009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK019 Is the case of another person's change at the same moment covered? [Coverage, Spec §Edge Cases, research.md §R7] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK020 Is it explained why opening a project counts as reading? [Assumption, Spec §Every tool that stores, research.md §R8] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
