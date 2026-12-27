# Tool-time network policy checklist: MG-2335

**Purpose**: Unit tests for the requirements of the send-time (tool-time) network policy
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Are the requests covered by the tool-time check enumerated (chat, tool rounds, model listing, permitted retries, batch)? [Completeness, Spec §FR-003]
- [x] CHK002 Is the behaviour for every way permission is withdrawn (offline, allowlist entry removed, local-network profile removed, port changed) specified? [Coverage, Spec §US1]
- [x] CHK003 Is the rule for combining set-up and live settings defined, including which code wins when both refuse? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK004 Is the behaviour defined when the live settings cannot be read? [Edge Case, Spec §FR-007]
- [x] CHK005 Is the order of checks (set-up policy, live policy, live-call guard, resolved addresses, connection) stated? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 Is "tool time" defined in terms a reader can test (the moment each request or round is about to be sent)? [Clarity, Spec §Background]
- [x] CHK007 Is the refusal text requirement specific (names the rule and says settings changed after the work started)? [Clarity, Spec §FR-002]
- [x] CHK008 Is "strict host matching" pinned to the MG-139/MG-170 rules with no new wildcard, suffix or prefix rule? [Clarity, Spec §FR-005]
- [x] CHK009 Is the frequency of reading the live settings stated (once per request, no caching)? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK010 Is the "live may only narrow" rule consistent between User Story 2, FR-001 and the edge cases? [Consistency]
- [x] CHK011 Is the redirect requirement consistent with MG-139 FR-007 and MG-1358 (never followed, target judged, never contacted)? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK012 Are no-resend and no-provider-switch requirements stated for a tool-time refusal and a redirect? [Coverage, Spec §FR-004]
- [x] CHK013 Is a change during an in-flight round addressed (not aborted; explicit cancel and revocation unchanged)? [Edge Case, Spec §Clarifications]
- [x] CHK014 Is a tool-time refusal classified for budget and attempt records (not sent, not charged, not uncertain)? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Isolation

- [x] CHK015 Do the requirements say what the live source may and may not read (network keys only; no credentials, prompts, project files; no URL user info in refusals)? [Privacy, Spec §FR-009]
- [x] CHK016 Is zero outbound connection in tests stated with the allowed stand-ins (127.0.0.1 servers, planted resolvers, planted settings)? [Isolation, Spec §FR-010]
- [x] CHK017 Is the old route (no live source) defined and protected by the existing MG-139/MG-170 tests? [Compatibility, Spec §FR-008, §SC-004]

## Acceptance Criteria and Traceability

- [x] CHK018 Are success criteria measurable (counts of requests reaching the stand-in, table size, 0 further rounds)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK019 Is the planted-revert failure of `backlog.r8_062.ac01` stated as an acceptance criterion? [Acceptance, Spec §SC-005]
- [x] CHK020 Does every FR trace to AC-1 or the old route, and are the GUI parts named as a split rather than planned? [Traceability, Spec §Traceability, Plan §Splits]
- [x] CHK021 Are the files shared with MG-2334 named, with the separation of fields and tests stated? [Dependency, Spec §Dependencies, Plan §Shared files]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Review 2026-12-22 (spec-ahead agent): 21/21 met after fixes: CHK001 FR-003 now enumerates the covered requests and
  local detection is declared out of scope; CHK002 User Story 1 scenario 2 adds the port change (`net.port`); CHK003
  FR-002 states that the set-up code wins when both refuse; CHK010/CHK011 the redirect edge case and FR-006 now use the
  same both-must-allow rule as the contract.
