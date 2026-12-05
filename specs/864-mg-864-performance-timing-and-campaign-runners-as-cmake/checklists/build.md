# Build Requirements Quality Checklist: Performance, timing and campaign runners as CMake scripts

**Purpose**: Merge-gate review of the requirements quality of MG-864 (domain set: build)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)
**Audience**: autonomous feature agent and the lead at merge; scope: this feature, out of scope per P2.

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is complete.

## Completeness

- [ ] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative ones (refusals, timeouts, missing programs)? [Completeness, Spec §User Stories 1-4]
- [ ] CHK002 Are the options of each runner (names and defaults) specified, so a caller can run them without reading the old PowerShell? [Completeness, Spec §FR-001, FR-004, FR-005; Plan §Design]
- [ ] CHK003 Is the list of dropped host-sampling fields named explicitly for each report? [Completeness, Spec §Context; data-model.md]
- [ ] CHK004 Are the guide updates specified by file, with the content each must state (command, dropped sampling, no deleted script)? [Completeness, Spec §US4, FR-008]
- [ ] CHK005 Is the behaviour for a benchmark hosted inside a consolidated test runner specified? [Completeness, Spec §US1-2, FR-003]

## Clarity

- [ ] CHK006 Is "a report the R6-276 checks accept" defined for each runner (gate folder via the performance-gate check; timing and campaign via the recorded field lists)? [Clarity, Spec §Assumptions, SC-001, SC-002]
- [ ] CHK007 Are success criteria measurable (exit codes, exact field lists, reference count 0, ctest list diff)? [Clarity, Spec §SC-001..SC-005]
- [ ] CHK008 Is "same fields minus the dropped host sampling" defined by a recorded list rather than by reference to the deleted scripts? [Clarity, data-model.md, Plan §Files expected-fields.json]
- [ ] CHK009 Are "timeout" values and units stated for each runner? [Clarity, Plan §Design, contracts/runners.md]

## Consistency

- [ ] CHK010 Do the requirements agree with the Clarifications (offline, 0 USD) and the plan Assumptions (exit 2 for refusals, no src/ change)? [Consistency, Spec §Clarifications, FR-006, FR-007; Plan §Assumptions]
- [ ] CHK011 Are the report field lists identical in spec, data model and contract? [Consistency, Spec §US2-3; data-model.md]
- [ ] CHK012 Is the test name list consistent between spec, plan and the prompt (governance.r6_perf_runner_cmake, governance.r6_repo_check_batch_parity)? [Consistency, Spec §SC-004]

## Error and exit-code semantics

- [ ] CHK013 Are exit codes defined for every outcome of every runner (ok, measured failure, refusal, timeout, check rejection) without introducing codes beyond 0/1/2 plus the passed-through campaign code? [Exit codes, Spec §US1-6, US2-2/3, US3-3/4, FR-007; contracts/runners.md]
- [ ] CHK014 Is it specified that a timed-out benchmark's metrics are reported as not measured, never as a pass? [Exit codes, Spec §US1-3, Edge Cases]

## Traceability

- [ ] CHK015 Does every acceptance scenario map to a named test case and an evidence file? [Traceability, Plan §Test driver cases, §Parity]
- [ ] CHK016 Is the parity evidence (cases, verdict definition, ctest -N diff) named with its file paths? [Traceability, Spec §FR-009; Plan §Parity]

## Constraints

- [ ] CHK017 Are the portable rule (no shell, PowerShell, OS-specific calls), Qt-free tooling, offline default and no download stated as requirements? [Constraints, Spec §FR-006; Plan §Technical Context]
- [ ] CHK018 Is it required that no credentials or home paths appear in committed evidence? [Constraints, Plan §Constitution Check VII]
- [ ] CHK019 Is the P2 boundary (no src/ change) stated, with the consequence for the stale product string recorded? [Constraints, Spec §Assumptions; Plan §Known issues]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
