# Cloud Integration Regression Checklist: MG-298

**Purpose**: Requirements-quality review of the cloud integration regression and the mock-versus-real smoke distinction
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement text satisfactory; it does not mean
the implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Does every one of the eight scope areas (credentials, consent, TLS, redirects, tool injection, cancellation, rate limits, budget accounting) map to at least one acceptance scenario? [Completeness, Spec §US1]
- [x] CHK002 - Are the stack layers and their composition order named so a reviewer can tell which decorator each case exercises? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the failover rules stated for every key-related status (401, 403) and every usage-limit status (429, spend limit, 529)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 - Is the manual account switch after a usage limit specified, including when it takes effect? [Completeness, Spec §US1 AS3]
- [x] CHK005 - Are the MCP refusal cases (unknown tool, missing grant) specified with their typed outcome and the no-state-change guarantee? [Completeness, Spec §FR-011]
- [x] CHK006 - Is the local compatible provider's consent exemption and its no-remote-fallback rule specified? [Completeness, Spec §US1 AS12]

## Requirement Clarity

- [x] CHK007 - Is "real" defined by an explicit, closed list of provenance and exchange conditions rather than by judgement? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the list of mock markers closed and are the fields it applies to named? [Clarity, Spec §Clarifications, contracts/smoke-evidence.md]
- [x] CHK009 - Is it clear why loopback alone never decides between real local and mock? [Clarity, Spec §Edge Cases]
- [x] CHK010 - Are the refusal codes (`smoke.mock_labelled_real`, `smoke.invalid_labelled_real`) and the under-claim warning defined with their triggering combinations? [Clarity, Spec §FR-013]
- [x] CHK011 - Is "promptly" for cancellation quantified? [Clarity, Spec §SC-004]

## Requirement Consistency

- [x] CHK012 - Do the remote-only request-id requirement and the MG-128 local evidence shape agree (MG-128 records no request id)? [Consistency, Spec §Clarifications]
- [x] CHK013 - Is the precedence between a record's self-declared `smoke_kind` and the manifest's declared kind defined without contradiction? [Consistency, Spec §Clarifications]
- [x] CHK014 - Is "mock wins over invalid" consistent with the refusal codes a mock-labelled-real record receives? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-002 (0 requests to non-loopback addresses) be verified objectively from the fake servers' records and the policy refusals? [Measurability, Spec §SC-002]
- [x] CHK016 - Is the expected count of real records (MG-128: 2) and the optional MG-181 handling stated so the acceptance is reproducible before and after the lead's merge? [Measurability, Spec §SC-003, §Edge Cases]
- [x] CHK017 - Is "mock and actual authorized provider smoke distinguished" traceable to a specific check output line per record? [Traceability, quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are malformed evidence inputs (non-object, unreadable, oversized) covered with an outcome that is never real? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Are cancellation before sending and during the wait both covered, with the account and budget effects stated? [Coverage, Spec §Edge Cases]
- [x] CHK020 - Is the spend limit expressed as a 429 without retry-after covered as a usage limit? [Coverage, research.md R1]
- [x] CHK021 - Is tool-result text that contains instructions covered with a requirement on what must not change afterwards? [Coverage, Spec §FR-007]

## Non-Functional, Security and Privacy

- [x] CHK022 - Is the offline/no-network constraint for the whole suite stated, including that no real key file is read? [Security, Spec §Assumptions, plan.md Constraints]
- [x] CHK023 - Are redaction requirements stated for keys in requests, audit records, notices and ledger summaries? [Privacy, Spec §US1 AS11]
- [x] CHK024 - Is the TLS requirement (peer verification, minimum version) stated rather than implied? [Security, Spec §FR-005]
- [x] CHK025 - Does the spec avoid real identities in fixtures (fake keys, run-time account labels)? [Privacy, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK026 - Is the dependency on MG-181 evidence arriving by a separate merge documented with its effect on the check? [Dependency, Spec §Assumptions]
- [x] CHK027 - Are the research sources for the provider facts identified, and is the absence of new sources justified? [Traceability, research.md]
- [x] CHK028 - Is preservation of historical gates and evidence stated as a requirement with a measurable outcome? [Completeness, Spec §FR-015, §SC-005]

## Notes

- Generated 2026-11-30 with defaults (depth: standard; audience: reviewer). All items intentionally left unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; real/mock classification rules, no account switch on 429/spend/529, redirect refusal and corrected cancellation charge cross-checked.
