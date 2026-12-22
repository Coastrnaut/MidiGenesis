# Network-safety Requirements Checklist: Offline switch stops sending (MG-4071)

**Purpose**: Unit tests for the requirements of MG-4071 on offline, consent, cancel, no resend and test isolation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all three network controls of the Models panel (mode, host, LAN server) named as changes that must reach the connection? [Completeness, Spec §FR-002]
- [ ] CHK002 Are all kept providers of the studio connection (compose chain, verb chain, API verb route session) named as dropped? [Completeness, Spec §FR-002]
- [ ] CHK003 Is a writer of the network settings outside the Models panel covered by a requirement? [Coverage, Spec §FR-001, US1/2]
- [ ] CHK004 Does the inventory give file and line, the settings held and whether a change reaches it, for every place the lead named (composer session, verb transport, verb panel, Proof E panel, song flow, API verb route, Claude Code route, Provider Studio, role tools, MCP)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "the stored network settings" defined precisely enough to know which fields form the key (mode, host and port, LAN server and port)? [Clarity, Spec §FR-001, Key Entities]
- [ ] CHK006 Is it stated which configuration changes cancel a running request and which do not? [Clarity, Spec §Clarifications, FR-003, FR-004]
- [ ] CHK007 Is "what arrived is kept" stated together with the no-resend rule? [Clarity, Spec §FR-003, Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do the requirements leave the existing stops (provider Offline, revoked consent) unchanged and say so? [Consistency, Spec §Edge Cases]
- [ ] CHK009 Is the no-silent-fallback or switch rule kept: does any requirement send elsewhere after a refusal? [Consistency, Spec §Assumptions, Plan Constitution III]

## Acceptance Criteria Quality

- [ ] CHK010 Are the success criteria counts (connections, requests, providers) and the 10 s bound measurable? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 Is a planted fault named for the key, and is a failing run before the fix required? [Measurability, Spec §SC-005, SC-006]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the equal-reload case (nothing changed) covered, so the budget ledger of the session is not reset by a no-op? [Edge Case, Spec §FR-004, US1/3]
- [ ] CHK013 Are the places with the same fault that are not fixed named for registration rather than silently left? [Coverage, Spec §FR-006 inventory, Assumptions]

## Privacy and Test Isolation

- [ ] CHK014 Do the requirements forbid outbound connections in the checks and contact with the approved LAN server and host? [Security, Spec §FR-007]
- [ ] CHK015 Do the requirements keep keys out of the checks (no key stored, none read or logged)? [Privacy, Spec §FR-007, Plan Constitution VII]

## Notes

- Reviewed item by item before tasks; see the notes on each item after review.
