# Docs Requirements Quality Checklist: Live engineering docs in backlog words

**Purpose**: Test the written requirements for the area, the wording rules, kept text and checks before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Requirement Completeness

- [ ] CHK001 Is every file in the area named, with its group? [Completeness, Spec §FR-001, Input table]
- [ ] CHK002 Is every untouched file (dated, generated, data) named? [Completeness, Spec §FR-003]
- [ ] CHK003 Is every kept-line reason listed with its owner? [Completeness, Spec §FR-007]
- [ ] CHK004 Are the evidence files named? [Gap, data-model]
- [ ] CHK005 Is the handling of the generated tool catalog stated? [Completeness, Spec §Edge Cases, research R1]

## Requirement Clarity

- [ ] CHK006 Is "quote" defined so a reviewer can tell a quote from living prose? [Clarity, research R2]
- [ ] CHK007 Is "dated entry" defined? [Clarity, Clarifications, research R2]
- [ ] CHK008 Is the replacement order (date or MG id first) stated with an example? [Clarity, Spec §FR-002, research R2]
- [ ] CHK009 Is "README files" bounded so the area cannot grow without notice? [Ambiguity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 Do the reason words in spec FR-007, research and the data model match? [Consistency]
- [ ] CHK011 Does the plan's file list agree with the spec's Input table and the "runbooks" clarification? [Consistency]
- [ ] CHK012 Is `backlog/plan.md` treated the same in the spec (FR-004) and research R1? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 Is SC-001 tied to a named command and file? [Measurability, Spec §SC-001]
- [ ] CHK014 Is SC-002 tied to a named check? [Measurability, Spec §SC-002]
- [ ] CHK015 Is SC-003 tied to blob hashes and the validate output? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK016 Is the case of a link to a dated record covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the case of `claude-md-proposal.md` (a proposal that quotes CLAUDE.md text) covered? [Edge Case, research R1]

## Dependencies and Assumptions

- [ ] CHK018 Are predecessors (MG-1184, MG-1185, MG-1053) and later owners (MG-1165, MG-1191, MG-1195) named? [Dependency, Spec §Assumptions]
- [ ] CHK019 Is it stated that CLAUDE.md is not edited and where its wording change lives? [Assumption, Spec §FR-006, Input]
