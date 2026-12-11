# Parked-status and research-review checklist: rp-231-curated-internal-research-view

**Purpose**: Unit tests for the requirements writing of this parked feature
**Created**: 2026-12-10

> Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean any work is done.
> `/speckit-implement` reads these markers but does not change them.

## Parked status

- [x] CHK001 Does the spec state at the top that the feature is PARKED until rc.2, with the owner's basis and time? [Completeness, Spec header]
- [x] CHK002 Is the unpark trigger (rc.2 plus the owner's Wave 0 words, recorded in the ledger notes) defined in plain words? [Clarity, Spec Clarifications]
- [x] CHK003 Is the rule that the feature is never deleted or archived in a documentation restructure written as a requirement, not only a note? [Completeness, Spec FR-007 or FR-006]
- [x] CHK004 Is it consistent across spec, plan, research, data model and quickstart that nothing is implemented before unparking? [Consistency]

## Boundaries

- [x] CHK005 Are research's prohibitions (no build, CTest, docs tool install or run, provider call, money) stated as requirements? [Completeness, Spec FR]
- [x] CHK006 Is the split between research's outputs and engineering's MG work named for every dependency? [Clarity, Spec Input, Plan Technical Context]
- [x] CHK007 Is privacy covered: no private run output, sealed material or private path in any output? [Coverage, Spec FR]

## Acceptance

- [x] CHK008 Does every success criterion give a count or percentage that a reader can recount? [Measurability, Spec SC]
- [x] CHK009 Is the verbatim ledger acceptance quoted and covered by at least one success criterion each? [Traceability, Spec Input, SC]
- [x] CHK010 Do the user stories give Given/When/Then or Given/Then scenarios for each priority? [Completeness, Spec User Stories]

## Clarity

- [x] CHK011 Are all special terms defined in the spec's terms list or entities, with no undefined words such as 'the test set' or 'fair share'? [Clarity, Spec Context]
- [x] CHK012 Is the text plain English with no pattern syntax a reader must decode? [Clarity, owner O-18:11]

## Coverage

- [x] CHK013 Are failure and edge cases (missing input, renamed record, conflicting decision) addressed? [Coverage, Spec Edge Cases]

## Dependencies

- [x] CHK014 Are predecessors listed as in the ledger row, including the cycle notes where an edge was dropped? [Dependency, Spec Input]
- [x] CHK015 Is the governing steer 11.10 question cited and its meaning stated? [Traceability, Spec Input]

## Feature

- [x] CHK016 Is 'resolves offline' defined as a checkable condition? [Clarity, Spec Clarifications]
- [x] CHK017 Is it explicit that the allowlist draft publishes nothing and publication needs separate owner words? [Consistency, Spec FR-003]
- [x] CHK018 Is the no-copy rule (owner 2026-12-10 15:14) carried into a requirement? [Completeness, Spec FR-002]

## Notes

- Review record follows below when the items are evaluated.
- Reviewed 2026-12-10 by the drafting research agent against spec.md and plan.md. CHK005 and CHK007 failed at first
  for RP-229..232 (no requirement named the build, CTest, provider, money and privacy limits); fixed by adding one
  requirement to each spec (FR-008 in RP-229 and RP-230, FR-007 in RP-231 and RP-232). RP-228 already had FR-005 and
  FR-006. All items met after the fix.
