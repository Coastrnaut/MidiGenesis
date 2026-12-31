# Count Line Checklist: MG-4951

**Purpose**: Test whether the requirements for the count line are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written. It says nothing about the code. The boxes are the reviewer's.

- [ ] CHK001 Is it defined for every state of an unfinished item in which number it is counted? [Completeness, Spec §FR-001 to FR-003]
- [ ] CHK002 Is the exact sentence given, and marked as waiting for the owner? [Clarity, Spec "Clarifications"]
- [ ] CHK003 Is it said what is shown when a number is 0? [Edge Case, Spec "Clarifications"]
- [ ] CHK004 Do the line and the legend use the same terms for the same items? [Consistency, Spec "Clarifications"]
- [ ] CHK005 Can the adding up of the numbers be checked? [Measurability, Spec §FR-004, §SC-002]
- [ ] CHK006 Is it stated that the behaviour of Resume doesn't change? [Scope, Spec §FR-005]
- [ ] CHK007 Is it said what the line doesn't predict (order, items held back by others)? [Clarity, Spec "Clarifications"]
