# Requirements Review Checklist: MG-587 One-step Claude connect

**Purpose**: Reviewer-owned "unit tests for the requirements" of the one-step Claude connect (security, privacy, error
states, human control, keyboard access, evidence).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the work is done.
Generated unchecked (depth: standard; audience: lead reviewer at the post-gate).

## Requirement Completeness

- [x] CHK001 - Are all persisted locations of connection state enumerated, with the key allowed in exactly one of them? [Completeness, Data model, Spec §FR-006, §FR-011]
- [x] CHK002 - Is every typed outcome listed with a user-facing meaning and a next action? [Completeness, Spec §FR-010]
- [x] CHK003 - Are the requirements for updating an existing Claude connection (new key, new model) stated, including which settings are preserved? [Completeness, Spec §US1-AS3, §FR-008]
- [x] CHK004 - Is the consent content (destination, data categories, cost note) specified for the statement shown before Connect? [Completeness, Spec §FR-001, §FR-007]
- [x] CHK005 - Are the requirements for the network allowlist change on success documented, including what is never removed? [Completeness, Spec §FR-016]

## Requirement Clarity

- [x] CHK006 - Is "newest Opus" defined by observable list fields (line, lifecycle, release date, list order) rather than by id text? [Clarity, Spec §FR-004, Research R3]
- [x] CHK007 - Is "best available" given an explicit ranking when no Opus exists? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "key shape" defined with explicit length and character rules? [Clarity, Spec §FR-002, Assumptions]
- [x] CHK009 - Is "one paste and one confirm" measurable as a count of person actions? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK010 - Do the commit order (key, consent, profile) and the rollback rule agree with "a failed connect leaves the previous state unchanged"? [Consistency, Spec §FR-012, §FR-017]
- [x] CHK011 - Is the no-Opus offer consistent with "no silent switch of model" and the owner's one-step promise? [Consistency, Spec §US3, CLAUDE.md Round 4 amendment]
- [x] CHK012 - Are the consent scope (persistent) and the existing consent revocation controls consistent? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [x] CHK013 - Is the key-absence criterion bounded to named artefacts (log capture, settings, consent file, profile JSON, workspace directory)? [Measurability, Spec §SC-003]
- [x] CHK014 - Is "zero network requests" stated for each pre-check refusal (shape, consent, cancel before start)? [Measurability, Spec §SC-004]
- [x] CHK015 - Are mock-backed results explicitly prevented from counting as a real connection? [Acceptance, Spec §NFR-002]

## Scenario Coverage

- [x] CHK016 - Are exception flows defined for 401, 403, 429/529, other HTTP errors, transport failures and malformed pages? [Coverage, Plan error mapping]
- [x] CHK017 - Is a recovery flow defined for a credential store, consent or settings write failure after a successful check? [Coverage, Recovery, Spec §FR-012]
- [x] CHK018 - Is cancellation during the check covered (what is stored, what is sent)? [Coverage, Spec Edge Cases]
- [x] CHK019 - Are multi-page and empty model lists covered? [Coverage, Spec §US1-AS2, §US3-AS3]

## Edge Case Coverage

- [x] CHK020 - Are pasted whitespace, epoch release dates, null versus missing `line`, deprecated and retired models addressed? [Edge Case, Spec Edge Cases]
- [x] CHK021 - Is a server that never stops paginating bounded with a typed failure? [Edge Case, Spec §NFR-003]
- [x] CHK022 - Is an error body that echoes the key addressed (redaction of displayed and logged text)? [Edge Case, Spec §FR-011]

## Non-Functional Requirements

- [x] CHK023 - Is the Qt/network-free core boundary stated for the connect decision logic? [NFR, Spec §NFR-001, Constitution II]
- [x] CHK024 - Are TLS, allowlist, redirect, size and time bounds required for the check request? [Security, Spec §FR-003]
- [x] CHK025 - Are keyboard operation and accessible names required for every dialog control and the status? [Accessibility, Spec §FR-015]
- [x] CHK026 - Is the absence of automatic retry or provider contact outside the Connect press required? [Human control, Spec §FR-013]
- [x] CHK027 - Is it stated that connect does not mutate the durable song workspace (no lock or revision interaction)? [Assumption, Spec Assumptions]

## Dependencies & Assumptions

- [x] CHK028 - Is the dependency on MG-586 (start screen) expressed as a seam that works without it? [Dependency, Spec §FR-014]
- [x] CHK029 - Are the documented model-list fields and their access date recorded with a source, and is the real check deferred to MG-606? [Assumption, Research, Spec Assumptions]
- [x] CHK030 - Is the divergence from the ledger binder documented? [Traceability, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
