# Network Egress (Redirect/Relay) Requirements Checklist: MG-3303

**Purpose**: Requirements quality for the no-redirect, no-relay proof on every transport path
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are all kinds of network object the census must find listed explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the allowed files and what each may contain stated exactly? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is every transport path of the guarded transport named? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the treatment of a redirect without a Location header specified? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "never follows redirects" defined in a way a census can prove? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "relay host" tied to the existing relay list rather than left undefined? [Clarity, Spec §US3]
- [x] CHK007 - Is it stated how comment lines are treated by the census? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the spec's three paths match the plan's test slots and the HTTPS GET answer? [Consistency]
- [x] CHK009 - Is the Claude Code program route excluded consistently in spec, research and edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are success criteria counted (connections 0, lookups 0, planted 2 of 2)? [Measurability, Spec §SC-001..004]
- [x] CHK011 - Is "sent once" (no resend after a redirect) measurable? [Measurability, Spec §FR-004]

## Scenario and Edge Coverage

- [x] CHK012 - Are all four redirect statuses (301, 302, 307, 308) covered on every path? [Coverage, Spec §US2]
- [x] CHK013 - Is a redirect to an allowed host covered (still not followed)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are planted failures defined for both census rules? [Coverage, Spec §FR-003]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Is the no-real-host, loopback-only rule stated for every test? [Security, Spec §FR-006]
- [x] CHK016 - Is the dependency on MG-168/MG-1358 behaviour stated as an assumption? [Assumption, Spec §Assumptions]
