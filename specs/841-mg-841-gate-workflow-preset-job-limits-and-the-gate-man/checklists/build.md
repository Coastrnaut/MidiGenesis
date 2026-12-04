# Build Requirements Quality Checklist: Gate workflow preset, job limits and the gate manifest in CMake

**Purpose**: Unit tests for the requirements of MG-841 (R6-265) before tasks and implementation (merge-gate depth)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience**: autonomous feature agent and the lead at merge

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Is the full default step list, with its order, stated in one requirement? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are all manifest keys and their order listed, including the conditional keys and when they appear? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the gate inputs (feature, steps, resume, commit, worktree, test regex, job count) all named with their defaults? [Completeness, Spec §FR-002, Contract gate-inputs]
- [ ] CHK005 - Are the repro and preflight steps' pass conditions specified? [Completeness, Spec §FR-010]
- [ ] CHK006 - Are the interrupted-run and failed-run resume cases both specified? [Completeness, Spec §US3]

## Requirement Clarity

- [ ] CHK007 - Is "the same manifest as before" defined by explicit comparison fields (keys, order, step names, exit codes, log paths, log hashes) and explicit exclusions (times, run ids, environment values)? [Clarity, Spec §US2]
- [ ] CHK008 - Is "log hash" defined precisely (algorithm, case, bytes hashed)? [Clarity, Spec §FR-005]
- [ ] CHK009 - Is "job limit" defined with a named setting and default values for the gate and for agents? [Clarity, Spec §FR-009]
- [ ] CHK010 - Is "shadow gate" defined, including who runs it and when? [Clarity, Spec §Key Entities, Assumptions]
- [ ] CHK011 - Are success criteria measurable (counts of steps, differences, re-run passed steps)? [Measurability, Spec §SC-001..SC-006]

## Requirement Consistency

- [ ] CHK012 - Do the requirements agree with the Clarifications (no Debug step; offline; run-gates.ps1 unchanged)? [Consistency, Spec §Clarifications, §FR-013]
- [ ] CHK013 - Do plan Assumptions agree with the spec (environment inputs, no default feature, encoding, powershell key)? [Consistency, Plan §Assumptions]
- [ ] CHK014 - Is the plan's handling of run-gates.ps1 (unchanged, wrapper prepared) consistent with the prompt's wrapper design, with the deviation stated? [Consistency, Plan §Run-gates.ps1, Spec §FR-013]

## Error and Exit-Code Semantics

- [ ] CHK015 - Is the gate's exit code defined for success, a failing step and each refusal? [Clarity, Spec §FR-006, §FR-007, §FR-008]
- [ ] CHK016 - Are refusal messages for unknown commit, tracked changes, stale source, step-list mismatch and unknown step specified? [Completeness, Contract gate-inputs]
- [ ] CHK017 - Is the behaviour for a missing feature id (stop before any step, no evidence) specified? [Edge Case, Spec §US1-3, §FR-002]
- [ ] CHK018 - Is it stated that no new studio CLI exit codes or diagnostics are introduced (tooling only)? [Consistency, Plan §Summary]

## Traceability

- [ ] CHK019 - Does each acceptance scenario map to one of the three named tests? [Traceability, Spec §SC-001..SC-005]
- [ ] CHK020 - Is the evidence location for the test runs and the shadow-gate plan named? [Traceability, Spec §SC-006]

## Constraints

- [ ] CHK021 - Is the portable rule (no PowerShell, cmd, Windows API, COM, .NET; standard CMake and CTest) stated as a requirement? [Constraint, Spec §FR-011]
- [ ] CHK022 - Are offline operation, no download and no credentials in evidence stated? [Constraint, Spec §Clarifications, §FR-011]
- [ ] CHK023 - Is the Qt-free core and the absence of product source changes stated? [Constraint, Spec §FR-011]
- [ ] CHK024 - Are the lead's safety limits (no full gate in the slot, no slot-2, no main-checkout evidence) reflected in the requirements or assumptions? [Constraint, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
