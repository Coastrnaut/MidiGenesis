# Network Egress (Redirect/Relay) Requirements Checklist: MG-3303

**Purpose**: Requirements quality for the no-redirect, no-relay proof on every transport path
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Are all kinds of network object the census must find listed explicitly? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the allowed files and what each may contain stated exactly? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is every transport path of the guarded transport named? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the treatment of a redirect without a Location header specified? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "never follows redirects" defined in a way a census can prove? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "relay host" tied to the existing relay list rather than left undefined? [Clarity, Spec §US3]
- [ ] CHK007 - Is it stated how comment lines are treated by the census? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do the spec's three paths match the plan's test slots and the HTTPS GET answer? [Consistency]
- [ ] CHK009 - Is the Claude Code program route excluded consistently in spec, research and edge cases? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Are success criteria counted (connections 0, lookups 0, planted 2 of 2)? [Measurability, Spec §SC-001..004]
- [ ] CHK011 - Is "sent once" (no resend after a redirect) measurable? [Measurability, Spec §FR-004]

## Scenario and Edge Coverage

- [ ] CHK012 - Are all four redirect statuses (301, 302, 307, 308) covered on every path? [Coverage, Spec §US2]
- [ ] CHK013 - Is a redirect to an allowed host covered (still not followed)? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Are planted failures defined for both census rules? [Coverage, Spec §FR-003]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Is the no-real-host, loopback-only rule stated for every test? [Security, Spec §FR-006]
- [ ] CHK016 - Is the dependency on MG-168/MG-1358 behaviour stated as an assumption? [Assumption, Spec §Assumptions]
