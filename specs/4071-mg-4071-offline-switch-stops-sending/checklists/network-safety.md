# Network-safety Requirements Checklist: Offline switch stops sending (MG-4071)

**Purpose**: Unit tests for the requirements of MG-4071 on offline, consent, cancel, no resend and test isolation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all three network controls of the Models panel (mode, host, LAN server) named as changes that must reach the connection? [Completeness, Spec §FR-002] Note: FR-002 names network mode, add or remove host, add or remove LAN server.
- [x] CHK002 Are all kept providers of the studio connection (compose chain, verb chain, API verb route session) named as dropped? [Completeness, Spec §FR-002] Note: FR-002 names compose chain, verb chain and the Claude API verb route session.
- [x] CHK003 Is a writer of the network settings outside the Models panel covered by a requirement? [Coverage, Spec §FR-001, US1/2] Note: FR-001 reads the stored settings for every route; US1 scenario 2 is the writer outside the panel.
- [x] CHK004 Does the inventory give file and line, the settings held and whether a change reaches it, for every place the lead named (composer session, verb transport, verb panel, Proof E panel, song flow, API verb route, Claude Code route, Provider Studio, role tools, MCP)? [Completeness, Spec §FR-006] Note: Inventory rows cover all ten places named by the lead plus the adapters' copies, each with file:line, holdings, reach and fault.

## Requirement Clarity

- [x] CHK005 Is "the stored network settings" defined precisely enough to know which fields form the key (mode, host and port, LAN server and port)? [Clarity, Spec §FR-001, Key Entities] Note: FR-001 and Key Entities list mode, host with port, LAN server with port.
- [x] CHK006 Is it stated which configuration changes cancel a running request and which do not? [Clarity, Spec §Clarifications, FR-003, FR-004] Note: Clarification 1: only a stored network change cancels; connect dialog, local offer and AI settings page keep today's behaviour.
- [x] CHK007 Is "what arrived is kept" stated together with the no-resend rule? [Clarity, Spec §FR-003, Edge Cases] Note: FR-003 says what arrived is kept and nothing is resent; Edge Cases cite MG-585.

## Requirement Consistency

- [x] CHK008 Do the requirements leave the existing stops (provider Offline, revoked consent) unchanged and say so? [Consistency, Spec §Edge Cases] Note: Edge Cases: provider Offline and revoked consent already stop sending, unchanged.
- [x] CHK009 Is the no-silent-fallback or switch rule kept: does any requirement send elsewhere after a refusal? [Consistency, Spec §Assumptions, Plan Constitution III] Note: Was missing in the spec text (only in the plan); added an edge case: a refusal is shown, no switch, no automatic offline planner.

## Acceptance Criteria Quality

- [x] CHK010 Are the success criteria counts (connections, requests, providers) and the 10 s bound measurable? [Measurability, Spec §SC-001..SC-004] Note: SC-001..SC-004 give counts (0 connections, 0 requests, 2 of 2 rebuilds) and a 10 s bound.
- [x] CHK011 Is a planted fault named for the key, and is a failing run before the fix required? [Measurability, Spec §SC-005, SC-006] Note: SC-005 names two planted faults; SC-006 requires the failing log before the fix.

## Scenario and Edge Case Coverage

- [x] CHK012 Is the equal-reload case (nothing changed) covered, so the budget ledger of the session is not reset by a no-op? [Edge Case, Spec §FR-004, US1/3] Note: FR-004 and US1 scenario 3 (kept provider reused while nothing changes).
- [x] CHK013 Are the places with the same fault that are not fixed named for registration rather than silently left? [Coverage, Spec §FR-006 inventory, Assumptions] Note: Inventory marks the composer run, open Proof E run, Claude Code route and the verb route cap and prices as named for registration.

## Privacy and Test Isolation

- [x] CHK014 Do the requirements forbid outbound connections in the checks and contact with the approved LAN server and host? [Security, Spec §FR-007] Note: FR-007: planted loopback servers only, no outbound connection, LAN server and host never contacted.
- [x] CHK015 Do the requirements keep keys out of the checks (no key stored, none read or logged)? [Privacy, Spec §FR-007, Plan Constitution VII] Note: Was partial (no key stored, but reading or logging not stated); FR-007 now says no key is read, copied or logged.

## Notes

- Reviewed item by item before tasks (15/15 met; CHK009 and CHK015 needed spec fixes, made in the same commit).
