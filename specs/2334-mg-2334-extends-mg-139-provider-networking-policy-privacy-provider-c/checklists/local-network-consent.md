# Local-network consent checklist: MG-2334

**Purpose**: Unit tests for the requirements of consent for a model server on another computer and the checked address
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 Is "non-loopback local provider" defined precisely enough to decide which servers get the new consent text? [Completeness, Spec §Background, §FR-001]
- [ ] CHK002 Are all statements the consent request must make listed (another computer, exact address, unencrypted, data categories, unchecked log)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK003 Is the text version and its effect on older grants specified? [Completeness, Spec §FR-003]
- [ ] CHK004 Are all request kinds that need consent enumerated (chat, model listing, tool rounds) under every consent policy? [Coverage, Spec §FR-004]
- [ ] CHK005 Are both places that enforce the checked address specified (the request at send time and the chain at build time)? [Completeness, Spec §FR-005, §FR-006]

## Requirement Clarity

- [ ] CHK006 Is address equality defined (normal form, what is ignored)? [Clarity, Spec §Clarifications, §FR-005]
- [ ] CHK007 Is the refusal content defined (code, both addresses as host:port, "nothing was sent")? [Clarity, Spec §FR-005]
- [ ] CHK008 Is it clear when the "unencrypted" notice appears (HTTP only)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 Are the data categories for a local-network server consistent with those of a server on this computer? [Consistency, Spec §FR-002]
- [ ] CHK010 Is the address check consistent with MG-139 redirect refusal and MG-170 profile rules (literals only)? [Consistency, Spec §Edge Cases, §US2]
- [ ] CHK011 Is the boundary with MG-3906 (resolved-address pinning) and MG-2335 (send-time allowlist) stated without overlap? [Consistency, Spec §Dependencies]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the no-grant, old-grant, matching and mismatching cases each covered by an acceptance scenario? [Coverage, Spec §US1, §US2]
- [ ] CHK013 Are revocation in flight and no-resend addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the behaviour without a checked address (old route) and for loopback servers (unchanged MG-1196 text) defined? [Edge Case, Spec §FR-007]

## Privacy and Isolation

- [ ] CHK015 Do the requirements exclude credentials, prompt text and URL user info from consent texts, refusals and logs? [Privacy, Spec §FR-008]
- [ ] CHK016 Is it stated how tests avoid any connection to a private address? [Isolation, Spec §FR-009]
- [ ] CHK017 Is the "log note probed on this computer" problem addressed explicitly (never presented as the other server's)? [Privacy, Spec §FR-002]

## Acceptance Criteria and Traceability

- [ ] CHK018 Are success criteria measurable (statement coverage, 0 network objects, a table of at least 6 pairs)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK019 Is the planted-revert failure of both tests an acceptance criterion? [Acceptance, Spec §SC-005]
- [ ] CHK020 Does every FR trace to AC-1, AC-2, the old route or privacy, and are GUI parts named as a split? [Traceability, Spec §Traceability, Plan §Splits]
- [ ] CHK021 Are the files shared with MG-2335 named with the separation of fields and tests? [Dependency, Plan §Shared files]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
