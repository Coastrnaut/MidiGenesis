# Requirements Review Checklist: MGL validate and plan lint run the engine preconditions

**Purpose**: Requirements-quality review (completeness, clarity, consistency, edge cases, offline, test honesty)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Are all validation surfaces that must gain the engine stage named explicitly? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the diagnostic fields to be carried over from the compile (code, location, path, message, hint) specified? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the CLI exit class for each kind of engine-stage error specified? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the patch-overlap case covered by a requirement and an acceptance scenario? [Completeness, Spec §US3]

## Requirement Clarity

- [ ] CHK005 Is "the strict compile" defined (engine fallback off, seed, base composition)? [Clarity, Spec §FR-001]
- [ ] CHK006 Is "P019-style plan" defined without depending on the recorded cell's text? [Clarity, Spec §Key Entities]
- [ ] CHK007 Is "plan lint" defined as a closed list of surfaces? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 Do FR-002 (errors) and the Clarifications (error, not warning) agree? [Consistency]
- [ ] CHK009 Is FR-006 (preview stays generator-free) consistent with FR-001 (validation runs engines)? [Consistency]
- [ ] CHK010 Does the plan's design (stage in the shared validation) match the spec's surface list, including MCP `mgl.lint`, which does not use the shared validation? [Consistency, Plan §Summary]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-004 objectively checkable with counts or codes? [Measurability]
- [ ] CHK012 Does each acceptance scenario state a failing outcome for today's behaviour (planted failure)? [Acceptance, Spec §US1]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is behaviour defined when a generator-free stage already failed (no duplicate error)? [Edge Case]
- [ ] CHK014 Is behaviour defined when the resource estimate is over the limits (no unbounded compile)? [Edge Case]
- [ ] CHK015 Is behaviour over a base composition defined? [Edge Case]
- [ ] CHK016 Is the seed dependence stated as an assumption with its limit? [Assumption]

## Non-Functional, Offline and Privacy

- [ ] CHK017 Is the offline rule (no provider, development plans only) stated as a requirement? [Spec §FR-007]
- [ ] CHK018 Is the warning set of valid plans required to be unchanged (no new noise)? [Spec §FR-003]

## Dependencies and Assumptions

- [ ] CHK019 Is the dependency on MG-831's shared validation recorded? [Dependency, Spec §Assumptions]
- [ ] CHK020 Is the guide-example corpus named as the false-positive guard? [Spec §US2]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
