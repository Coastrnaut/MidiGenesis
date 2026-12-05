# Build Requirements Quality Checklist: Goldens, re-pin cause and lab binaries drop

**Purpose**: Unit tests for the requirements of MG-859 (merge-gate depth; audience: autonomous feature agent and the lead at merge)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including the negative (refusal, defect) cases of its tool? [Completeness, Spec §User Stories 1-4]
- [ ] CHK002 - Are all six CTest names that must keep existing listed by name? [Completeness, Spec §FR-006]
- [ ] CHK003 - Are all files to delete (scripts, harnesses, helper, planted server, forwarder) enumerated so `git ls-files` emptiness is checkable? [Completeness, Spec §FR-007, Plan §Summary]
- [ ] CHK004 - Are every caller of the deleted scripts (guides, CMake comments, fixture notes) named as needing an update? [Completeness, Spec §FR-010]
- [ ] CHK005 - Is the byte-identical golden requirement tied to a concrete run (real goldens, fresh build, named classes) and an evidence record? [Completeness, Spec §US1 scenario 8, FR-008]

## Clarity

- [ ] CHK006 - Are success criteria measurable (counts, 100% parity cases, empty name diff, 0 tracked files)? [Clarity, Spec §SC-001..004]
- [ ] CHK007 - Is "parity" defined (exit code and defect lines per case, current tree plus every planted case)? [Clarity, Spec §FR-008]
- [ ] CHK008 - Is "stale build" defined precisely enough to test (binary or last-build stamp older than a tracked input)? [Clarity, Spec §US1 scenario 3, Plan §Design]
- [ ] CHK009 - Is the split between the CMake front end and the mg_repo_check subcommand stated, with which side starts programs? [Clarity, Spec §Context, Plan §A1]

## Consistency

- [ ] CHK010 - Do the requirements agree with the Clarifications (offline, 0 USD) and the plan Assumptions (A1-A8)? [Consistency]
- [ ] CHK011 - Are the command names identical across spec, plan and contracts (`goldens update`, `goldens check-pins`, `repin-cause`, `lab-bin`, `model-ref-single-source`)? [Consistency]
- [ ] CHK012 - Does the spec's tool table agree with the plan's file layout and test registrations? [Consistency, Plan §Project Structure]

## Error and exit-code semantics

- [ ] CHK013 - Are exit codes (0, 1, 2) and their message prefixes specified for every tool, with no new codes? [Error semantics, Contracts]
- [ ] CHK014 - Is the "refusal writes nothing" rule stated for every refusal path? [Error semantics, Spec §US1, US4]
- [ ] CHK015 - Are failure paths of child programs (MCP session, regression tool, windeployqt, captures, git) specified? [Coverage, Spec §Edge Cases, Plan §Design]

## Traceability

- [ ] CHK016 - Does every acceptance scenario map to a named CTest and an evidence file under .autonomy/evidence/MG-859/? [Traceability, Spec §FR-006, FR-008]
- [ ] CHK017 - Is the parity record location (tests/repo_check/parity/r6-284.json and parity.md) and its checking test named? [Traceability, Spec §US5]

## Constraints

- [ ] CHK018 - Is the Qt-free, offline, no-download, portable (no Windows-only headers, cmd or powershell) constraint stated? [Constraints, Spec §FR-009]
- [ ] CHK019 - Is privacy in evidence covered (no home paths, no credentials; temporary roots redacted)? [Constraints, Plan §Constitution VII, A6]
- [ ] CHK020 - Is the boundary "no src/ or include/ change" stated? [Constraints, Plan §Constitution II]
