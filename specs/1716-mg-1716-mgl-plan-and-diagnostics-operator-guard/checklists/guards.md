# Guard Requirements Checklist: MGL operator guards (MG-1716)

**Purpose**: Requirements-quality review of the format same-file refusal, the patch-beyond-song and unknown-track refusals, codes and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are the exit code, message and "no write" rule of the format refusal all stated? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is the stable code for a patch beyond the song named in the spec, not only in the plan? [Gap, Spec §FR-002]
- [ ] CHK003 Are both surfaces (CLI exit 5, MCP ok false) stated for the unknown-track refusal? [Completeness, Spec §FR-003]
- [ ] CHK004 Is it stated which other commands see the new patch refusal (compile, studio check), since the patch stage is shared? [Gap, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is "beyond the last section" defined precisely (first patch bar after the song's last bar; pickup numbering)? [Clarity, Spec §FR-002, Edge Cases]
- [ ] CHK006 Is "same file by any spelling" defined by file-system identity and the tested spellings named? [Clarity, Clarifications, Assumptions]
- [ ] CHK007 Is the measured starting state (which ACs are already met) recorded? [Clarity, plan.md Summary]

## Requirement Consistency

- [ ] CHK008 Do the spec, plan and contract use the same message texts and exit codes? [Consistency, contracts/cli.md]
- [ ] CHK009 Is the new-code decision consistent with "codes never renamed or reused"? [Consistency, Spec §FR-006, research.md R2]

## Acceptance Criteria Quality

- [ ] CHK010 Does each AC have a named test and a planted fault that must fail it? [Measurability, Spec §FR-005]
- [ ] CHK011 Are SC-001..SC-003 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [ ] CHK012 Is the allowed path (format `--out` to a new file) kept as a scenario? [Coverage, Spec §US1]
- [ ] CHK013 Are a patch that starts inside and runs past the end, and a plan with no bars, explicitly placed in or out of scope? [Edge Case, Edge Cases]
- [ ] CHK014 Is a `--base` project's length (not the plan's) stated as the measure when patching an existing project? [Gap]

## Dependencies and Constraints

- [ ] CHK015 Are the regenerated goldens (registry, manifest digest, census table) named? [Dependency, plan.md Design]
- [ ] CHK016 Is the Qt-free core constraint recorded for the patch change? [Constitution, plan.md]

## Notes

- `/speckit-implement` reads these markers and does not change them.
