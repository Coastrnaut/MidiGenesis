# Provider Smoke Requirements Quality Checklist: MG-181 Actual provider smoke

**Purpose**: Unit tests for the requirements of the real provider smoke (scope, authorized networking, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality criterion satisfied; it does
not mean implementation is complete. Generated unchecked (autonomous run, not owner approval).

## Requirement Completeness

- [ ] CHK001 - Are all requests that may reach the Claude host enumerated with an upper bound per kind? [Completeness, Spec §FR-005, §SC-001]
- [ ] CHK002 - Is the behaviour defined when the key file is missing, unreadable, empty or malformed? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Are the evidence fields for both providers listed exhaustively (ids, usage incl. cache/reasoning, stop reasons, timings, hashes, cost)? [Completeness, Spec §FR-009]
- [ ] CHK004 - Are the owner approvals quoted verbatim with date and scope in the requirements? [Completeness, Spec §Owner approvals]
- [ ] CHK005 - Is the local model's license and source recorded as a requirement? [Completeness, Spec §Owner approvals]

## Requirement Clarity

- [ ] CHK006 - Is "approved model id" defined precisely, including dated snapshots? [Clarity, Spec §FR-012]
- [ ] CHK007 - Is "validated output" defined so that a fallback cannot be reported as validated? [Clarity, Spec §FR-013]
- [ ] CHK008 - Is the cost line defined for the case where no prices are entered? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "account 1" defined as the first account in file order rather than an e-mail? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 - Is the effort setting consistent with the approved scope (a request parameter, no extra request)? [Consistency, Spec §Assumptions]
- [ ] CHK011 - Do the repair rules (one repair turn, no repair of max_tokens) agree with the MG-173 rules? [Consistency, Spec §Edge Cases]
- [ ] CHK012 - Is the audit placement (plain in evidence, transcript in memory) consistent with "no prompt text beyond the brief"? [Consistency, Spec §FR-014, §FR-009]

## Acceptance Criteria Quality

- [ ] CHK013 - Can the request count bound be verified from evidence alone? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is the "no secrets in evidence" criterion verifiable by a scan with a defined secret list? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are authentication, permission, rate, spend and overload failures each specified to stop without retry or account switch? [Coverage, Spec §FR-010]
- [ ] CHK016 - Is the case "listing succeeds but approved model absent" specified to send no plan request? [Coverage, Spec §US1-AS2]
- [ ] CHK017 - Is the response model differing from the listed id addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is a local-server outage specified to leave the Claude section unaffected? [Coverage, Spec §FR-015]

## Non-Functional (security, privacy, offline default)

- [ ] CHK019 - Is the endpoint restriction (HTTPS, single allowlisted host, approved-remote mode) stated as a requirement independent of the tool's defaults? [Security, Spec §FR-002]
- [ ] CHK020 - Is consent scoped to destination, provider and model and limited to this session? [Security, Spec §FR-003]
- [ ] CHK021 - Is it stated that the product's offline default is unchanged by this feature? [Gap]
- [ ] CHK022 - Is the exclusion of the tool from default test runs stated, with guard rails covered by mocks? [Coverage, Spec §FR-011]

## Dependencies and Assumptions

- [ ] CHK023 - Are the dependencies on MG-168..MG-180 components named? [Dependency, Plan §Summary]
- [ ] CHK024 - Is the assumption that no workspace header is needed documented with the failure behaviour if wrong? [Assumption, Research §R1]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
