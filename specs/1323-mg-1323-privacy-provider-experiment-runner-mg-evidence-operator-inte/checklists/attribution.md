# Attribution Requirements Quality Checklist: MG-1323

**Purpose**: Review the requirements for per-failure attribution, the one-429 rule, the single shared outage rule and
the read-only boundary before implementation.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all three attribution values and every reason value enumerated? [Completeness, Spec §FR-002]
- [x] CHK002 Is the precedence between reasons (kind first, then confirmed, unconfirmed, no feed, feed older, no incident) specified so that each failure gets exactly one attribution? [Completeness, Spec §FR-002, Gap]
- [x] CHK003 Are the provider-side kinds that can be attributed `incident` named exactly? [Completeness, Spec §FR-003]
- [x] CHK004 Is the set of kinds that are always `unrelated` named, including the 429 rate limit? [Completeness, Spec §FR-004]
- [x] CHK005 Is listing every feed incident with the failures it covers (possibly none) required? [Completeness, Spec §FR-008]
- [x] CHK006 Are the exit codes for each outcome (no outage, outage, wrong usage, unreadable, refusal, disagreement) stated? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK007 Is "feed older than the failure" defined with a precise time comparison? [Clarity, Spec §Clarifications]
- [x] CHK008 Are incident span bounds (inclusive) and an open incident defined? [Clarity, Spec §Edge Cases]
- [x] CHK009 Is "independent failure sequence" defined so the view never derives one input from the other? [Clarity, Spec §Assumptions]
- [x] CHK010 Is "counted" on a row defined the same way as the shared rule's counting set? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK011 Do FR-005 (the verdict is the shared rule's) and US3 (agreement) avoid any second outage rule? [Consistency, Spec §FR-005, §US3]
- [x] CHK012 Is the attribution of an open confirmed incident consistent with the "feed older" rule (an open incident covers later times)? [Consistency, Spec §FR-002, Gap]
- [x] CHK013 Are the refusals the same as the shared rule's command, with no new refusal codes except the disagreement? [Consistency, Spec §FR-001, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK014 Are the acceptance's three cases (confirmed incident, ambiguous feed, unrelated failures) each covered by a scenario? [Coverage, Spec §US1]
- [x] CHK015 Is the planted fault "outage inferred from one 429" covered both with and without a covering confirmed incident? [Coverage, Spec §US2]
- [x] CHK016 Are no-feed, failed-before-sending, overlapping confirmed and unconfirmed incidents, and mock labelling covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Boundary

- [x] CHK017 Is the read-only boundary stated (no pause, key switch, resend, fetch, program start, credential read)? [Security, Spec §FR-007]
- [x] CHK018 Is the operator-only part (paid lanes, saving a real feed, decisions from the view) separated from agent work? [Scope, Spec §Who runs what]
- [x] CHK019 Are success criteria measurable on planted inputs (100% expected attribution, both 429 lanes, verdict equality, zero connections)? [Measurability, Spec §SC-001..SC-004]

## Dependencies

- [x] CHK020 Is the dependency on MG-1351 (readers, rule, feed shape) stated with the implementation order? [Dependency, Spec §Input, §Assumptions]

## Notes

- Review 2026-12-22: CHK002, CHK010 and CHK012 failed first; spec gained FR-009 (precedence and `counted`) and the
  open-incident edge case, then all 20 items were met.

- `/speckit-implement` reads checklist state but does not change markers.
