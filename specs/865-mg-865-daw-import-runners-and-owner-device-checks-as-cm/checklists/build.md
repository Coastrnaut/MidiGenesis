# Build Requirements Quality Checklist: DAW import runners and owner device checks as CMake scripts

**Purpose**: Merge-gate review of the requirements (spec, plan, contract) for MG-865 (R6-289)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is complete.

## Requirement Completeness

- [ ] CHK001 Does every behaviour of the four owner scripts (run, dry run, skip, refuse) have a Given/When/Then scenario? [Completeness, Spec §User Stories 1-3]
- [ ] CHK002 Are negative scenarios specified for each runner (absent DAW, timeout cap, sha256 mismatch, already staged, existing project folder, remote session, tools not built, bad kind)? [Completeness, Spec §US1-2]
- [ ] CHK003 Are the planted defects of the owner-scripts check enumerated for each rule (layout, portability, dry run, GPU, MIDI, Hyper-V, guides)? [Completeness, Spec §US4]
- [ ] CHK004 Is the fate of each deleted file and of the shared helper used by the Hyper-V script specified? [Completeness, Spec §FR-009]
- [ ] CHK005 Are the documents that must name the new commands listed explicitly? [Completeness, Spec §FR-014]

## Requirement Clarity

- [ ] CHK006 Are the success criteria measurable (counts of tests, dry-run starts, .ps1 files, stale references, ctest name diff)? [Clarity, Spec §SC-001..SC-005]
- [ ] CHK007 Is "dry run" defined precisely (prints planned steps, final line, exit 0, starts no program, writes no file)? [Clarity, Spec §FR-002]
- [ ] CHK008 Is "skipped" distinguished from "pending" and from success by explicit exit codes? [Clarity, Spec §FR-003, Key Entities]
- [ ] CHK009 Is "Remote Desktop session" defined by an observable signal? [Clarity, Spec §US2 scenario 1]
- [ ] CHK010 Is "stand-in program" defined well enough that the dry-run test is unambiguous? [Clarity, Spec §US3]

## Requirement Consistency

- [ ] CHK011 Do the requirements agree with the Clarifications (owner runs real checks; agents dry-run; offline, 0 USD)? [Consistency, Spec §Clarifications, FR-015]
- [ ] CHK012 Do the plan Assumptions (exit codes, no `--list` in dry runs, OBSERVED instead of prompts) agree with the spec scenarios and edge cases? [Consistency, Plan §Assumptions]
- [ ] CHK013 Are the CTest names and pass texts consistent between spec FR-011, the plan Tests section and the contract? [Consistency]
- [ ] CHK014 Are the timeout caps (300 s REAPER, 1800 s Live) stated identically in spec, plan and contract? [Consistency, Spec §FR-004]

## Error and Exit-Code Semantics

- [ ] CHK015 Is every exit code (0, 1, 2, 3, 4) defined once with its meaning, and are the old PowerShell codes 0-3 kept unchanged? [Clarity, Spec §Key Entities]
- [ ] CHK016 Is it stated that no script reports success without the DAW or device result (no faked pass)? [Coverage, Spec §FR-003]
- [ ] CHK017 Is the owner-scripts check's exit and output format (ERROR lines, OK line, exit 0/1/2) specified? [Clarity, Contract]

## Traceability

- [ ] CHK018 Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §Independent Test lines]
- [ ] CHK019 Is the evidence file for parity and the ctest name diff named? [Traceability, Spec §FR-013]
- [ ] CHK020 Is the parity requirement (both verdicts, same-commit deletion, identical `ctest -N`) stated as a requirement rather than a note? [Traceability, Spec §FR-013]

## Constraints

- [ ] CHK021 Are the portability constraints (no powershell, cmd, Win32, COM, .NET, download) stated for the new code? [Constraint, Spec §FR-010]
- [ ] CHK022 Is the Qt-free core and no-src/ boundary stated? [Constraint, Plan §Technical Context]
- [ ] CHK023 Are privacy rules (user profile path redaction in logs and evidence, no user paths committed) specified? [Constraint, Spec §FR-008]
- [ ] CHK024 Is it stated that no credentials are read or written by any owner script? [Constraint, Gap]
- [ ] CHK025 Are accepted losses of Windows-only behaviour documented instead of silently dropped? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
