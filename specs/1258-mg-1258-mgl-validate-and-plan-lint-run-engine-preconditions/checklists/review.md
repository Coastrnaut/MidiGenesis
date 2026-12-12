# Requirements Review Checklist: MGL validate and plan lint run the engine preconditions

**Purpose**: Requirements-quality review (completeness, clarity, consistency, edge cases, offline, test honesty)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all validation surfaces that must gain the engine stage named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 Are the diagnostic fields to be carried over from the compile (code, location, path, message, hint) specified? [Completeness, Spec §FR-002]
- [x] CHK003 Is the CLI exit class for each kind of engine-stage error specified? [Completeness, Spec §FR-004]
- [x] CHK004 Is the patch-overlap case covered by a requirement and an acceptance scenario? [Completeness, Spec §US3]

## Requirement Clarity

- [x] CHK005 Is "the strict compile" defined (engine fallback off, seed, base composition)? [Clarity, Spec §FR-001]
- [x] CHK006 Is "P019-style plan" defined without depending on the recorded cell's text? [Clarity, Spec §Key Entities]
- [x] CHK007 Is "plan lint" defined as a closed list of surfaces? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 Do FR-002 (errors) and the Clarifications (error, not warning) agree? [Consistency]
- [x] CHK009 Is FR-006 (preview stays generator-free) consistent with FR-001 (validation runs engines)? [Consistency]
- [x] CHK010 Does the plan's design (stage in the shared validation) match the spec's surface list, including MCP `mgl.lint`, which does not use the shared validation? [Consistency, Plan §Summary]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-004 objectively checkable with counts or codes? [Measurability]
- [x] CHK012 Does each acceptance scenario state a failing outcome for today's behaviour (planted failure)? [Acceptance, Spec §US1]

## Scenario and Edge Case Coverage

- [x] CHK013 Is behaviour defined when a generator-free stage already failed (no duplicate error)? [Edge Case]
- [x] CHK014 Is behaviour defined when the resource estimate is over the limits (no unbounded compile)? [Edge Case]
- [x] CHK015 Is behaviour over a base composition defined? [Edge Case]
- [x] CHK016 Is the seed dependence stated as an assumption with its limit? [Assumption]

## Non-Functional, Offline and Privacy

- [x] CHK017 Is the offline rule (no provider, development plans only) stated as a requirement? [Spec §FR-007]
- [x] CHK018 Is the warning set of valid plans required to be unchanged (no new noise)? [Spec §FR-003]

## Dependencies and Assumptions

- [x] CHK019 Is the dependency on MG-831's shared validation recorded? [Dependency, Spec §Assumptions]
- [x] CHK020 Is the guide-example corpus named as the false-positive guard? [Spec §US2]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
- Review 2026-12-12 (lead agent): all 20 items evaluated against spec.md, plan.md and contracts/validation.md and met.
  CHK010: MCP `mgl.lint` does not call the shared validation; plan §Summary and §Structure add the stage to it
  explicitly, matching FR-005. CHK012: US1 scenarios fail today (validation ok); US2/US3-guard scenarios are the
  false-positive guards.
