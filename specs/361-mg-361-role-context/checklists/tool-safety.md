# Tool Safety and Context Requirements Quality Checklist: MG-361 Role context

**Purpose**: A reviewer-owned check of the requirements for role context and per-role tools. It checks the requirements, not the implementation.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

A checked box (`[x]`) means the reviewer judged that the requirement meets the criterion. It does not mean the implementation is done.

## Exact Scope and Stable References

- [x] CHK001 - Is "selected bars" defined precisely, including the note-start rule, the track filter and what happens to an empty track list? [Clarity, Spec §FR-001, §US1]
- [x] CHK002 - Are the stable references (revision id, token, content revision, note ids) listed explicitly? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the context built from the task's base revision rather than the current head, with the reason given? [Clarity, Spec §FR-001, §Clarifications]

## Minimized Payload

- [x] CHK004 - Are the budget bounds and the never-truncate rule for locks and references specified? [Completeness, Spec §FR-002]
- [x] CHK005 - Is the minimization rule defined (no title, no path-like or secret-like text), with a refusal code? [Clarity, Spec §FR-003]
- [x] CHK006 - Is determinism (identical bytes for the same input) required in a way that can be measured? [Measurability, Spec §SC-001]

## Per-Role Bounds and Admissibility

- [x] CHK007 - Are the per-role cap (12) and the provider limits (20 strict, 24 optional, 16 union) both stated, and are they consistent with each other? [Consistency, Spec §FR-004, §FR-006]
- [x] CHK008 - Are the read, analyze and propose classes defined from metadata that a model cannot change? [Clarity, Spec §FR-005]
- [x] CHK009 - Are write-to-main, shell, network, file, code and export tools excluded explicitly, together with the file-workspace tools? [Coverage, Spec §FR-005, §Assumptions]
- [x] CHK010 - Is the rule that offline-only roles get no tools, and that non-proposing roles get no propose tool, specified? [Completeness, Spec §FR-004, §US2]
- [x] CHK011 - Is the exclusion of identity, path, session and project fields from offered schemas required? [Coverage, Spec §US2 AC3]

## Staged Proposals Only

- [x] CHK012 - Is it required that a tool-produced change can only become a candidate on a draft branch, and that main never changes, with a guard that detects a change? [Completeness, Spec §FR-008, §US3]
- [x] CHK013 - Is the behavior specified for calls to tools that were not offered and for schema-invalid input? [Edge Case, Spec §US3, §Edge Cases]

## Recording

- [x] CHK014 - Is the content of the `task.context` record specified, including the rule that no context, prompt or response text is stored? [Clarity, Spec §FR-009, §SC-004]

## Honesty and Dependencies

- [x] CHK015 - Is it stated that only mocks are used and that no claim of benefit is made before MG-375? [Assumption, Spec §FR-010, §Assumptions]
- [x] CHK016 - Are the dependencies on the provider factory's consent, budget and isolation chain documented as out of scope here? [Dependency, Spec §Assumptions]
- [x] CHK017 - Are the research sources (S580–S586) traced to the decisions they support? [Traceability, plan research.md]

## Notes

- All items are left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; durability/orchestration rules cross-checked against the fault-injection, crash and lifecycle tests and the lead-assigned integration (unified store, budget link, move-only permit).
