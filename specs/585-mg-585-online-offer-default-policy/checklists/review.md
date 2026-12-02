# Review Checklist: MG-585 Online-offer default policy

**Purpose**: Reviewer-owned requirements-quality checks (unit tests for the spec's English) before the gate
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement quality satisfied; it does not mean the work is done.
Generated unchecked; `/speckit-implement` reads but never changes these markers. Depth: standard; audience: lead
reviewer at gate time.

## Requirement Completeness

- [x] CHK001 - Is "outbound connection" defined, including whether loopback connections count? [Completeness, Spec §Assumptions]
- [x] CHK002 - Are all transitions into offline enumerated, each with a reason id? [Completeness, Spec §FR-004, data-model]
- [x] CHK003 - Are the stored choice values, the settings key and the fail-closed parse rule all specified? [Completeness, Spec §FR-007]
- [x] CHK004 - Is the content of an announcement (reason, message, retry hint, provider) specified? [Completeness, Spec §Key Entities]
- [x] CHK005 - Are the documents that must change named exhaustively, with what statement they must carry? [Completeness, Spec §FR-009]
- [x] CHK006 - Is the constitution version change and its semantic-versioning class stated? [Completeness, Spec §US5]

## Requirement Clarity

- [x] CHK007 - Is "accepts" unambiguous: accepted in this session, for one named provider, with the MG-486 consent? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "announced" defined as a produced announcement object rather than an implied UI message? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "automatic switch" distinguished from a person's explicit choice in measurable terms? [Clarity, Spec §FR-005]
- [x] CHK010 - Is "uncertain request" tied to the Round 3 definition (dispatched, outcome unknown)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Is the new default consistent with the Round 3 rule that reopening never triggers requests? [Consistency, Spec §Clarifications]
- [x] CHK012 - Is the stricter "no automatic remote/loopback switch" consistent with MG-493's person-chosen "switch provider" pause choice? [Consistency, Spec §FR-005]
- [x] CHK013 - Do the constitution amendment and the CLAUDE.md owner amendment state the same five safeguards? [Consistency, Spec §FR-009]
- [x] CHK014 - Is the plan's statement that the policy does not use the durable workspace consistent with "all edits through the durable workspace" (choice is a preference, not song data)? [Consistency, plan §Design]

## Acceptance Criteria Quality

- [x] CHK015 - Is SC-001 measurable with a named instrument (offline probe) and exact thresholds (0 and 0)? [Measurability, Spec §SC-001]
- [x] CHK016 - Are the probe's pass conditions (exit code, state line, violations, proxy attempts) listed? [Measurability, contracts]
- [x] CHK017 - Is the inherited polling blind spot of the probe stated as a limit rather than hidden? [Acceptance Criteria, research §2]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are consent revocation after acceptance and deletion of the consent record covered? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Is "AI accepted but no provider configured" covered with a defined mode and message? [Coverage, Spec §Edge Cases]
- [x] CHK020 - Are smoke runs and automated tests required never to accept the offer or write the stored choice? [Coverage, Spec §Edge Cases, contracts §Settings]
- [x] CHK021 - Are repeated identical fallback triggers addressed (exactly one announcement per transition)? [Edge Case, Spec §FR-004a]

## Non-Functional Requirements

- [x] CHK022 - Are privacy requirements for announcements and stored choice explicit (no keys, e-mail addresses, prompt text)? [Security, Spec §FR-011]
- [x] CHK023 - Is the Qt-free/network-free placement of the policy required and verifiable by the core-only build? [Constraint, Spec §FR-008]
- [x] CHK024 - Is keyboard and screen-reader access explicitly delegated to the surface that presents the offer (MG-586), since this feature has no new UI? [Accessibility, Spec §Assumptions]
- [x] CHK025 - Is the absence of lock/revision effects stated (the policy never mutates the song)? [Coverage, Spec §Assumptions]

## Dependencies, Assumptions and Evidence

- [x] CHK026 - Is the dependency direction to MG-586..591 (they consume the policy) documented? [Dependency, Spec §Assumptions]
- [x] CHK027 - Is the binder divergence (Round 4 IDs unknown to the ledger) and the CLAUDE.md ownership divergence recorded? [Traceability, Spec §Divergences]
- [x] CHK028 - Is prior regression coverage named (MG-297 probe selftest/negative/smoke, MG-486 consent, MG-493 failover)? [Coverage, Spec §FR-012, quickstart]
- [x] CHK029 - Is a red-phase log required before implementation? [Evidence, plan §Constitution Check]

## Notes

- Items stay unchecked for the lead (agent rules).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
