# Line-end pin checklist: requirements quality

**Purpose**: Check that the scope, the unchanged content and the proof are fully and clearly required
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

- [ ] CHK001 Is the scope given as exact path rules? [Clarity, Spec §FR-001]
- [ ] CHK002 Is it stated what happens to binary files and to more exact rules? [Completeness, Spec §FR-002]
- [ ] CHK003 Is "Windows checkout" defined? [Clarity, Spec §Assumptions]
- [ ] CHK004 Is the failure output defined well enough to find the file? [Clarity, Spec §FR-003]
- [ ] CHK005 Is "nothing stored changes" measurable? [Measurability, Spec §FR-005, §SC-002]
- [ ] CHK006 Is the handling of records that hold the CRLF form stated? [Coverage, Spec §Clarifications]
- [ ] CHK007 Do scope and assumptions agree on the scripts that are left out? [Consistency, Spec §FR-001, §Assumptions]
- [ ] CHK008 Does each story have Given/When/Then scenarios, a refusing one included? [Coverage, Spec §US1, §US2]
- [ ] CHK009 Are holdout material and the network excluded in writing? [Privacy, Spec §Edge Cases, §Assumptions]
