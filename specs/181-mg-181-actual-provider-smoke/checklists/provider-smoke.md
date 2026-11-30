# Provider Smoke Requirements Quality Checklist: MG-181 Actual provider smoke

**Purpose**: Unit tests for the requirements of the real provider smoke (scope, authorized networking, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality criterion satisfied; it does
not mean implementation is complete. Generated unchecked (autonomous run, not owner approval).

## Requirement Completeness

- [x] CHK001 - Are all requests that may reach the Claude host enumerated with an upper bound per kind? [Completeness, Spec §FR-005, §SC-001]
- [x] CHK002 - Is the behaviour defined when the key file is missing, unreadable, empty or malformed? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are the evidence fields for both providers listed exhaustively (ids, usage incl. cache/reasoning, stop reasons, timings, hashes, cost)? [Completeness, Spec §FR-009]
- [x] CHK004 - Are the owner approvals quoted verbatim with date and scope in the requirements? [Completeness, Spec §Owner approvals]
- [x] CHK005 - Is the local model's license and source recorded as a requirement? [Completeness, Spec §Owner approvals]

## Requirement Clarity

- [x] CHK006 - Is "approved model id" defined precisely, including dated snapshots? [Clarity, Spec §FR-012]
- [x] CHK007 - Is "validated output" defined so that a fallback cannot be reported as validated? [Clarity, Spec §FR-013]
- [x] CHK008 - Is the cost line defined for the case where no prices are entered? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "account 1" defined as the first account in file order rather than an e-mail? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK010 - Is the effort setting consistent with the approved scope (a request parameter, no extra request)? [Consistency, Spec §Assumptions]
- [x] CHK011 - Do the repair rules (one repair turn, no repair of max_tokens) agree with the MG-173 rules? [Consistency, Spec §Edge Cases]
- [x] CHK012 - Is the audit placement (plain in evidence, transcript in memory) consistent with "no prompt text beyond the brief"? [Consistency, Spec §FR-014, §FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Can the request count bound be verified from evidence alone? [Measurability, Spec §SC-001]
- [x] CHK014 - Is the "no secrets in evidence" criterion verifiable by a scan with a defined secret list? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are authentication, permission, rate, spend and overload failures each specified to stop without retry or account switch? [Coverage, Spec §FR-010]
- [x] CHK016 - Is the case "listing succeeds but approved model absent" specified to send no plan request? [Coverage, Spec §US1-AS2]
- [x] CHK017 - Is the response model differing from the listed id addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is a local-server outage specified to leave the Claude section unaffected? [Coverage, Spec §FR-015]

## Non-Functional (security, privacy, offline default)

- [x] CHK019 - Is the endpoint restriction (HTTPS, single allowlisted host, approved-remote mode) stated as a requirement independent of the tool's defaults? [Security, Spec §FR-002]
- [x] CHK020 - Is consent scoped to destination, provider and model and limited to this session? [Security, Spec §FR-003]
- [x] CHK021 - Is it stated that the product's offline default is unchanged by this feature? [Gap]
- [x] CHK022 - Is the exclusion of the tool from default test runs stated, with guard rails covered by mocks? [Coverage, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK023 - Are the dependencies on MG-168..MG-180 components named? [Dependency, Plan §Summary]
- [x] CHK024 - Is the assumption that no workspace header is needed documented with the failure behaviour if wrong? [Assumption, Research §R1]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; CHK021 resolved by an Assumptions amendment (offline default unchanged); scope, budget and key-handling items cross-checked against the evidence notes.
