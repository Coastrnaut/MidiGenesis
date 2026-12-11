# Tools Requirements Quality Checklist: tools/ledger and tools/evidence without rounds

**Purpose**: Test the written requirements for the command renames, aliases, backlog-view lookup, kept strings and evidence before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Requirement Completeness

- [ ] CHK001 Is every round-named command and option a person types listed by its old and new spelling? [Completeness, Spec §FR-002, research R1]
- [ ] CHK002 Are all three round-named source files and the build listing that names them covered? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the readers of ledger keys and dated paths named, with the reason each stays? [Completeness, Spec §Edge Cases, research R3]
- [ ] CHK004 Is the list of before/after captures that prove "unchanged" written down by file name? [Completeness, Spec §SC-002..SC-004, research R4]
- [ ] CHK005 Is the plan generator named precisely enough to know which outputs must match? [Gap, Spec §FR-004, US2]

## Requirement Clarity

- [ ] CHK006 Is "alias" defined as same stdout, stderr and exit code, with no extra warning? [Clarity, Spec §FR-002, contract]
- [ ] CHK007 Is the line between a string "compared by a recorded output" and one "only printed to a person" stated so a reviewer can sort each message? [Clarity, Spec §FR-007]
- [ ] CHK008 Is "backlog view" tied to one file path and the fallback order stated? [Clarity, Spec §FR-004, research R2]
- [ ] CHK009 Is the other-meaning list given by exact phrase? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK010 Do the spec's clarified names (`plan-block`, `--block`) match the plan, research and contract? [Consistency]
- [ ] CHK011 Does FR-004's "read from the backlog view" agree with research R2's "keep the search order"? [Consistency, Spec §FR-004, research R2]
- [ ] CHK012 Is the `amend-round6` command handled in both spec and plan? [Consistency, Spec §FR-002, plan Summary]

## Acceptance Criteria Quality

- [ ] CHK013 Can SC-001 ("0 commands carry a round word") be counted from a named list? [Measurability, Spec §SC-001]
- [ ] CHK014 Is SC-005 tied to the inventory command and the kept-lines file? [Measurability, Spec §SC-005, FR-010]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is the case of a feature present in both the backlog view and a dated plan file with different text covered? [Edge Case, research R2]
- [ ] CHK016 Are CTest case files that call the old spellings covered (kept unchanged as alias proof)? [Coverage, plan Technical Context]
- [ ] CHK017 Is the case of usage text that a test compares covered? [Edge Case, Spec §FR-007, research R3]

## Dependencies, Assumptions and Safety

- [ ] CHK018 Are the predecessors (MG-1184, MG-1185, MG-1189) and the later owners (MG-1165, MG-1195) named? [Dependency, Spec §Assumptions, FR-009]
- [ ] CHK019 Is it stated that registration paths, ledger contents and frozen generator records are not touched, with a named check? [Assumption, Spec §FR-005, quickstart]
