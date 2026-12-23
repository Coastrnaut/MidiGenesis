# Local-network consent checklist: MG-2334

**Purpose**: Unit tests for the requirements of consent for a model server on another computer and the checked address
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Is "non-loopback local provider" defined precisely enough to decide which servers get the new consent text? [Completeness, Spec §Background, §FR-001]
- [x] CHK002 Are all statements the consent request must make listed (another computer, exact address, unencrypted, data categories, unchecked log)? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 Is the text version and its effect on older grants specified? [Completeness, Spec §FR-003]
- [x] CHK004 Are all request kinds that need consent enumerated (chat, model listing, tool rounds) under every consent policy? [Coverage, Spec §FR-004]
- [x] CHK005 Are both places that enforce the checked address specified (the request at send time and the chain at build time)? [Completeness, Spec §FR-005, §FR-006]

## Requirement Clarity

- [x] CHK006 Is address equality defined (normal form, what is ignored)? [Clarity, Spec §Clarifications, §FR-005]
- [x] CHK007 Is the refusal content defined (code, both addresses as host:port, "nothing was sent")? [Clarity, Spec §FR-005]
- [x] CHK008 Is it clear when the "unencrypted" notice appears (HTTP only)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Are the data categories for a local-network server consistent with those of a server on this computer? [Consistency, Spec §FR-002]
- [x] CHK010 Is the address check consistent with MG-139 redirect refusal and MG-170 profile rules (literals only)? [Consistency, Spec §Edge Cases, §US2]
- [x] CHK011 Is the boundary with MG-3906 (resolved-address pinning) and MG-2335 (send-time allowlist) stated without overlap? [Consistency, Spec §Dependencies]

## Scenario and Edge Case Coverage

- [x] CHK012 Are the no-grant, old-grant, matching and mismatching cases each covered by an acceptance scenario? [Coverage, Spec §US1, §US2]
- [x] CHK013 Are revocation in flight and no-resend addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the behaviour without a checked address (old route) and for loopback servers (unchanged MG-1196 text) defined? [Edge Case, Spec §FR-007]

## Privacy and Isolation

- [x] CHK015 Do the requirements exclude credentials, prompt text and URL user info from consent texts, refusals and logs? [Privacy, Spec §FR-008]
- [x] CHK016 Is it stated how tests avoid any connection to a private address? [Isolation, Spec §FR-009]
- [x] CHK017 Is the "log note probed on this computer" problem addressed explicitly (never presented as the other server's)? [Privacy, Spec §FR-002]

## Acceptance Criteria and Traceability

- [x] CHK018 Are success criteria measurable (statement coverage, 0 network objects, a table of at least 6 pairs)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK019 Is the planted-revert failure of both tests an acceptance criterion? [Acceptance, Spec §SC-005]
- [x] CHK020 Does every FR trace to AC-1, AC-2, the old route or privacy, and are GUI parts named as a split? [Traceability, Spec §Traceability, Plan §Splits]
- [x] CHK021 Are the files shared with MG-2335 named with the separation of fields and tests? [Dependency, Plan §Shared files]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Review 2026-12-22 (spec-ahead agent): 21/21 met after one fix: CHK001 "non-loopback local provider" also matched
  allowlisted public HTTPS compatible hosts, which would have been told "your local network"; FR-001 now names the
  MG-170 private ranges, a new edge case keeps public compatible hosts on the cloud texts, and research R1, the data
  model and the plan use a pure `isPrivateLanHost` helper (netpolicy.h, shared file with MG-2335, separate function).
