# Provider Studio Requirements Quality Checklist: MG-292 Provider studio UX

**Purpose**: Unit tests for the requirements of the provider studio (offline default, no background network,
consent, credentials, cost, transcripts, mock labelling, constraints and evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does
not mean the implementation is complete. Generated unchecked; depth standard; audience PR reviewer.

## Requirement Completeness

- [x] CHK001 - Are all four studio modes and their default enumerated with how each maps to the persisted provider choice? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Does the spec list every moment at which contact is forbidden (startup, idle, settings edits, section switching)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all provider actions that require consent enumerated, including local servers? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 - Are requirements for revoking a single grant and all grants both specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the credential facts the panel shows (source, active e-mail, masked key, account list) fully listed? [Completeness, Spec §FR-005]
- [x] CHK006 - Are the persisted preference fields, defaults and ranges documented? [Completeness, Clarifications, data-model]

## Requirement Clarity

- [x] CHK007 - Is "no background network" defined by measurable signals (attempts, host lookups, network objects)? [Clarity, Spec §SC-001, Clarifications]
- [x] CHK008 - Is the content and size of the status-check request specified? [Clarity, Clarifications]
- [x] CHK009 - Is the worst-case cost formula and its label stated unambiguously, including when it reads "unknown"? [Clarity, Spec §FR-008, US4]
- [x] CHK010 - Is "masked key" defined by an exact display form? [Clarity, Spec §US3]
- [x] CHK011 - Is the mock label wording requirement specific enough to prevent presenting a mock as a real model? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK012 - Is the studio's consent rule for local servers consistent with the adapter-level consent rules (stricter, not conflicting)? [Consistency, Assumptions]
- [x] CHK013 - Are failover rules (401/403 automatic, 429/spend/529 manual) consistent with the existing key-file amendment? [Consistency, Spec §FR-006]
- [x] CHK014 - Is mock mode consistent with "offline default" (persisted provider stays Offline)? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 - Are success criteria SC-001..SC-005 each objectively measurable with a stated count or percentage? [Measurability, Spec §SC]
- [x] CHK016 - Is the minimum idle duration for the no-network criterion specified? [Measurability, Spec §SC-001]
- [x] CHK017 - Is "exactly one check request" for an allowed action defined against an observable loopback mock? [Measurability, Spec §SC-002]

## Scenario Coverage

- [x] CHK018 - Are gate-failure scenarios (no model, network offline, endpoint refused, no key, accounts exhausted) each covered? [Coverage, Spec §US2, Edge Cases]
- [x] CHK019 - Are revocation-during-action and usage-limit scenarios addressed? [Coverage, Edge Cases]
- [x] CHK020 - Are restart/persistence scenarios specified for every studio preference? [Coverage, Spec §SC-005]

## Edge Case Coverage

- [x] CHK021 - Are invalid prices, future settings versions and unwritable transcript directories handled in requirements? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is the behaviour defined when the price row belongs to a different model than the selected one? [Edge Case, research R4]

## Non-Functional Requirements

- [x] CHK023 - Are accessibility requirements (accessible names) stated for all new controls? [Non-Functional, Spec §FR-013]
- [x] CHK024 - Are secrecy requirements (no key text in UI, settings, transcripts, logs) stated with a verifiable criterion? [Security, Spec §SC-003]
- [x] CHK025 - Are privacy requirements for transcripts (redaction, off by default, sharing flags) explicit? [Privacy, Spec §FR-010]

## Dependencies, Constraints and Evidence

- [x] CHK026 - Is the reuse of existing modules (consent, budget, privacy, transcripts, key file, adapters) documented as a dependency with no new network code? [Dependency, Assumptions, plan]
- [x] CHK027 - Is the Qt-free core constraint and the absence of new third-party dependencies or licenses stated? [Constraint, plan Constitution Check]
- [x] CHK028 - Are research sources (S072, S074) and the decision not to add new sources recorded? [Traceability, research]
- [x] CHK029 - Are the required evidence artefacts (red-phase log, build/test logs) and the regression suites to rerun named? [Evidence, quickstart, plan]
- [x] CHK030 - Is it explicit that no real model or real network is used in validation and that any real-provider validation is separate? [Honesty, Spec §Assumptions, quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline default, consent before every provider action, masked keys, no auto account switch on 429 and fail-closed budget cross-checked against tests.
