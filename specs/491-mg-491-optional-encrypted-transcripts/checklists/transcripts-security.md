# Encrypted transcripts requirements quality checklist: MG-491

**Purpose**: Reviewer-owned unit tests for the MG-491 requirements (default off, ciphertext at rest, wrong user, no plaintext fallback, deletion/TTL, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is the default state (off, no retention) defined for both new and upgraded workspaces? [Completeness, Spec §FR-001, US1]
- [x] CHK002 - Are all refusal conditions for saving enumerated (off, unredacted, too large, no audit row, duplicate, cipher failure)? [Completeness, Spec §FR-002..FR-004]
- [x] CHK003 - Is the stored content (what is encrypted, as one unit) defined? [Completeness, Clarifications]
- [x] CHK004 - Are delete-one, delete-all and purge-expired each specified with what they leave intact? [Completeness, Spec §FR-006, §FR-009]

## Requirement Clarity

- [x] CHK005 - Is "current-user scope" defined, including the computer binding and the application entropy? [Clarity, research R1]
- [x] CHK006 - Is "no plaintext fallback" stated as an absolute requirement with no exception path? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the expiry rule (fixed at save time, purge when expiry <= now) unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the relationship to the existing MG-179/MG-180 transcript and audit files stated without conflicting authority? [Consistency, Assumptions]
- [x] CHK009 - Are integrity requirements consistent with the vendor's warning that corrupted data may decrypt? [Consistency, research R1]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-005 measurable (counts and byte searches) rather than descriptive? [Measurability, Spec SC]
- [x] CHK011 - Is the substitute evidence for "different user" stated, with the real cross-account check marked owner-only? [Measurability, Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are corrupted, foreign and wrong-context ciphertext cases all covered? [Coverage, Spec US2-3]
- [x] CHK013 - Is turning transcripts off with existing transcripts covered? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is retention outside 1..365 covered? [Edge Case, Spec Edge Cases]

## Non-Functional: privacy, security, network

- [x] CHK015 - Are residual copies (journal pages, backups, exports) disclosed as limits rather than promised away? [Privacy, Spec Edge Cases, research R3]
- [x] CHK016 - Is it explicit that listing never decrypts? [Privacy, Spec §FR-007]
- [x] CHK017 - Is the absence of any network activity or key download stated? [Security, Gap]
- [x] CHK018 - Is portability (ciphertext bound to the Windows account) stated for users? [Privacy, Gap -> MG-492]

## Dependencies and Evidence

- [x] CHK019 - Are dependencies on MG-179 redaction and MG-490 audit rows documented? [Dependency, Design basis]
- [x] CHK020 - Are test-only ciphers labelled so they cannot be mistaken for real protection evidence? [Traceability, quickstart]

## Notes

- Generated for reviewer use; left unchecked by the agent.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; transactional reservation, append-only audit, DPAPI ciphertext-only transcripts, port-only dialog and pause-not-switch failover cross-checked against tests.
