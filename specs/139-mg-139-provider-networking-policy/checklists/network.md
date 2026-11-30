# Network Policy Requirements Quality Checklist: MG-139 Provider networking policy

**Purpose**: Unit-test the requirements for the default-offline guarantee, mode semantics, allowlist matching, refusal reasons, redirects and documentation
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Is the behaviour of every mode defined for each endpoint class (loopback, allowlisted HTTPS, unlisted HTTPS, plain-HTTP remote, IP literal)? [Completeness, Spec §FR-002..FR-006]
- [x] CHK002 Are the stable reason codes enumerated so callers and tests can rely on them? [Gap, Spec §FR-008]
- [x] CHK003 Are requirements defined for how a user adds or removes allowlist entries, including the known Anthropic entry? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is "matches an allowlist entry" defined precisely (exact host, case, trailing dot, effective port)? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK005 Are the refused IP ranges named explicitly rather than described generally? [Clarity, Spec §FR-006]
- [x] CHK006 Is "zero network calls" defined observably (no connection attempt, not merely no response)? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK007 Are local-only and approved-remote consistent about loopback (allowed in both)? [Consistency, Spec §US2, US3]
- [x] CHK008 Is the requirement that configuring an endpoint never changes the mode consistent with the existing local-LLM gating story? [Consistency, Spec §Clarifications, FR-001]

## Acceptance Criteria Quality

- [x] CHK009 Is the endpoint table in User Story 3 complete enough (≥ 12 cases) to measure SC-002? [Measurability, Spec §SC-002]
- [x] CHK010 Can SC-004 (no document claims loopback-only) be verified objectively? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 Are malformed, empty, overlong and non-HTTP(S) URLs covered by explicit refusal requirements? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are redirect requirements stated for both same-host and cross-host redirects? [Coverage, Spec §FR-007]
- [x] CHK013 Are invalid or tampered persisted settings addressed (fall back to offline)? [Edge Case, Gap]

## Dependencies and Scope

- [x] CHK014 Are the boundaries with MG-169 (credentials), MG-170 (SSRF/DNS) and MG-171 (consent) stated so nothing is silently assumed done? [Dependency, Spec §Assumptions]
- [x] CHK015 Is the requirement that the composition core stays network-free traceable to a verifiable check? [Traceability, Spec §FR-009]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK002, CHK003 and CHK013 were gaps; spec amended (FR-008 code list, FR-011 allowlist management, FR-012 invalid settings). CHK012: FR-007 forbids following any redirect, covering same-host and cross-host. CHK015: core network-freedom is enforced by the existing Qt-free core build and repo-hygiene tests. All 15 items satisfied.
