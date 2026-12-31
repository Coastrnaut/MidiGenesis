# Reading Checklist: A note value is no metre (MG-5030)

**Purpose**: Are the requirements clear about when a fraction is a metre?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: a ticked box means that a reviewer finds the requirement well written. The boxes are left for an outside reader.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## The rule

- [x] CHK001 (g34d) Is it clear for which fractions the rule holds and which words make them a metre? [Clarity, Spec §FR-001]
- [x] CHK002 (g34d) Is "1/2 time feel" decided without a second reading? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK003 (g34d) Is it stated what happens to a metre elsewhere in the text? [Completeness, Spec §FR-002]
- [x] CHK004 (g34d) Is it stated that such a note value gives no line? [Completeness, Spec §FR-002]

## Stored requests and one table

- [x] CHK005 (g34d) Is it clear which stored requests keep their earlier metre? [Consistency, Spec §FR-003, §SC-002]
- [x] CHK006 (g34d) Is there one table for both features, with no second list that could differ? [Consistency, Spec §FR-003]
- [x] CHK007 (g34d) Are the outcomes countable, with one fault that must be caught? [Measurability, Spec §SC-001]
- [x] CHK008 (g34d) Is the dependency on MG-4310 stated? [Dependency, Spec §Assumptions]
