# Provider Settings Requirements Quality Checklist: MG-172 Provider settings

**Purpose**: Reviewer-owned unit tests for the MG-172 requirements (offline default, no hardcoded model version, secure profile migration, authorized networking, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked (autonomous run; depth Standard; audience: lead reviewer at gate).

## Requirement Completeness

- [x] CHK001 - Is the default provider specified for every load situation (fresh, missing, invalid, unreadable, future-version settings)? [Completeness, Spec §FR-001, US6]
- [x] CHK002 - Are all fields of the provider settings and their persisted names/ranges documented? [Completeness, data-model.md]
- [x] CHK003 - Are requirements defined for which legacy keys are migrated and to which new fields? [Completeness, Spec §FR-011, Assumptions]
- [x] CHK004 - Is the behaviour specified when a legacy secret is valid but a key is already stored? [Completeness, Clarifications]
- [x] CHK005 - Are requirements defined for removing a stored API key and for the shown status text? [Completeness, Spec US2]
- [x] CHK006 - Are add and remove requirements for local profiles both specified, including persistence? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK007 - Is the model id rule stated precisely enough (length, allowed characters, first character) to be tested? [Clarity, Spec §FR-003]
- [x] CHK008 - Is "key-like value" defined objectively (key-name words and value rule)? [Clarity, Clarifications]
- [x] CHK009 - Is the workspace id format defined with an exact pattern and cited source? [Clarity, Spec §FR-010, research.md R1]
- [x] CHK010 - Is "no hardcoded model version" defined by a measurable scan rule and scope (which directories)? [Clarity, Spec §SC-002, Clarifications]
- [x] CHK011 - Are the limit ranges and the meaning of 0 for the request limit unambiguous? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK012 - Are the consent requirements consistent with MG-171 (loopback needs none, remote always gated, limits disclosed)? [Consistency, Spec §FR-009, US4]
- [x] CHK013 - Is the endpoint requirement consistent with the MG-139/MG-170 policy deciding at send time rather than at save time? [Consistency, Spec §FR-004, Edge Cases]
- [x] CHK014 - Are the credential requirements consistent with MG-169 (validation codes, storage location, redaction)? [Consistency, Spec §FR-007]
- [x] CHK015 - Is the workspace header requirement consistent with the MG-168 scope-limit assumption it replaces? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK016 - Is each success criterion stated as a count or percentage that a test can check (connections, hits, bytes)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK017 - Is the migration oracle (secret bytes absent from the raw file) independent of the code under test? [Measurability, Spec §SC-003]
- [x] CHK018 - Is idempotence of migration stated as an observable criterion? [Measurability, Spec US6 scenario 4]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are refusal reasons specified for each Claude gate (offline mode, host not allowlisted, no model, no key, no consent)? [Coverage, Clarifications, Edge Cases]
- [x] CHK020 - Is the credential store write-failure path specified (no fallback storage)? [Edge Case, Spec Edge Cases]
- [x] CHK021 - Are revocation-during-job requirements specified for studio workflows? [Coverage, Gap, research.md R5]
- [x] CHK022 - Are wrong-typed settings values (for example text in a numeric limit) covered? [Edge Case, Spec Edge Cases]

## Non-Functional (Security, Privacy, Accessibility)

- [x] CHK023 - Is it required that neither keys nor key-like text appear in settings, logs, status texts or the migration report? [Security, Spec §FR-007, §FR-011]
- [x] CHK024 - Is header-injection safety of the workspace id addressed by the format requirement? [Security, research.md R1]
- [x] CHK025 - Are accessible names required for every new interactive control? [Accessibility, Spec §SC-006]
- [x] CHK026 - Is the offline-default invariant preserved for the core and for any code path added by this feature (no new transport)? [Security, plan.md Constitution Check]

## Dependencies, Evidence and Regression

- [x] CHK027 - Are MG-167..MG-171 dependencies and their unchanged behaviour (historical tests) listed in the gate? [Dependency, plan.md Gate]
- [x] CHK028 - Is the requirement that no real network call, real key or spending occurs in tests stated, with Credential Manager cleanup? [Assumption, Spec §SC-007, quickstart.md]
- [x] CHK029 - Is the external fact source (official API overview URL and access date) recorded for every API-shaped requirement? [Traceability, research.md]
- [x] CHK030 - Are owner-only decisions (enable provider, real key, spending, MG-181) recorded as blockers rather than approved? [Assumption, Clarifications]

## Notes

- Items are evaluated by the lead reviewer; `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the offline default with no built-in model id (a test scans src/ and include/), secure migration that never leaves key-like values in settings, the workspace-id pattern guarding header injection, schema-subset refusal before any provider call, unknown-tool refusal running no handler of that turn, and streaming off by default with no partial score commit; all tests use 127.0.0.1 mocks and fake keys, real provider validation stays MG-181.

## Key-file amendment (owner decision 2026-11-30; for lead review)

- [x] CHK031 - Are all new key-file controls listed with accessible-name requirements? [FR-013]
- [x] CHK032 - Is it specified that only the key-file path and the selected e-mail are persisted, never a key, and that migration keeps them? [FR-014]
- [x] CHK033 - Is it specified that an automatic failover is not persisted as an explicit selection and that notices never enter composition metadata? [FR-015]
- [x] CHK034 - Is the consent flow still required before any request made with a key-file account? [FR-009, FR-015]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; key-file controls with accessible names, only the path and selected e-mail persisted (migration keeps them), failover not persisted as a selection, consent still required before any request.
