# Build Requirements Quality Checklist: Checks batch: research register, source register and research review

**Purpose**: Merge-gate review of the requirements quality of MG-854 (R6-278) for the autonomous feature agent and the
lead at merge (domain set: build).
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done.

## Completeness

- [ ] CHK001 Does every behaviour of the four ported checks have Given/When/Then acceptance scenarios? [Completeness, Spec §US1-US3]
- [ ] CHK002 Are negative cases specified for each check (planted defects, unreadable input, usage errors)? [Completeness, Spec §US2, §Edge Cases]
- [ ] CHK003 Is the union-merge damage scenario (two branches, union-merged Markdown view) specified with its expected rules? [Completeness, Spec §US2-3]
- [ ] CHK004 Are the protocol `freeze` and `manifest` actions specified, not only `check`? [Completeness, Spec §FR-001, §US3-4]
- [ ] CHK005 Is the fate of every file that imports a deleted script stated (kept, ported or retired)? [Completeness, Spec §Assumptions]

## Clarity

- [ ] CHK006 Are success criteria measurable (counts of tests, cases, names, files)? [Clarity, Spec §SC-001..SC-004]
- [ ] CHK007 Is "verdict" defined (exit code, defect lines/count, digest)? [Clarity, Spec §Key Entities, Plan §Parity run]
- [ ] CHK008 Is "planted case" defined, and is the number of cases per check stated? [Clarity, Spec §US2]
- [ ] CHK009 Is the non-ASCII title folding scope stated rather than left as "Unicode-aware"? [Clarity, Plan §A1]

## Consistency

- [ ] CHK010 Do the requirements agree with the Clarifications answer (offline, 0 USD)? [Consistency, Spec §Clarifications, §FR-010]
- [ ] CHK011 Do the plan's assumptions agree with the spec's (register reader kept, replay retired)? [Consistency, Plan §Assumptions]
- [ ] CHK012 Are the 7 preserved CTest names identical across spec, plan and registration table? [Consistency, Spec §FR-006, Plan §Registrations]

## Error and exit-code semantics

- [ ] CHK013 Are exit codes 0/1/2 specified per subcommand with no new code? [Spec §FR-002, contracts/cli.md]
- [ ] CHK014 Are the output streams of usage and I/O errors specified (stderr for the validator)? [Spec §FR-002, Plan §source-register]

## Traceability

- [ ] CHK015 Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK016 Are all evidence files named with their location? [Traceability, Spec §Traceability]

## Constraints

- [ ] CHK017 Are the Qt-free, portable (no Win32/cmd/powershell), offline and no-process-start constraints stated? [Spec §FR-005, §FR-010]
- [ ] CHK018 Is the privacy rule (no home paths or credentials in committed evidence) stated? [Spec §FR-011]
- [ ] CHK019 Is the product boundary (no src/ or mg_core change) stated? [Spec §FR-010, Plan §A7]

## Notes

- `/speckit-implement` reads these markers but does not change them.
