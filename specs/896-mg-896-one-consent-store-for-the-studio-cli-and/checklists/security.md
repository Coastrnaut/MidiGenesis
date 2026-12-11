# Security, Privacy and Migration Requirements Checklist: One consent store (MG-896)

**Purpose**: Unit tests for the requirements of MG-896 (consent rules, fail-closed behaviour, legacy import,
concurrency, parity and golden regeneration)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are both kinds of grant (song, provider) and their identity fields specified? [Completeness, Spec §FR-002, Key Entities]
- [x] CHK002 - Is every entry point of both routes that reads or writes consent named (record, show, send, provider show, window grant/revoke/revoke-all)? [Completeness, Spec §FR-003, §FR-005]
- [x] CHK003 - Are the store location rules complete for all three cases (environment variable, explicit settings file, per-user default)? [Completeness, Spec §FR-013]
- [x] CHK004 - Are the new diagnostic codes and their exit behaviour documented (store damaged, store busy)? [Completeness, Spec §Edge Cases, contracts]
- [x] CHK005 - Are the exact fields the store may hold enumerated, so anything else is excluded? [Completeness, Spec §FR-011]
- [x] CHK006 - Is the `consent show` output change (new `provider_grants`) specified with fields and order? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK007 - Is "imported once" defined by a concrete marker and its key format, consistent between spec and data model? [Clarity, Spec §FR-008, Key Entities, data-model]
- [x] CHK008 - Is "damaged" defined for the store file and for a legacy row (which conditions fail closed)? [Clarity, Spec §FR-009]
- [x] CHK009 - Is the bounded lock wait quantified? [Clarity, Spec §FR-014, Assumptions]
- [x] CHK010 - Is the consent anchor defined (where kept, when made, that it is not a secret and not consent)? [Clarity, Spec §FR-002, Key Entities]
- [x] CHK011 - Is it clear which actor and time an imported grant carries for each legacy location? [Clarity, Spec §FR-006, §FR-007, Clarifications]

## Requirement Consistency

- [x] CHK012 - Are the fail-closed rules consistent between Edge Cases, FR-009 and the Clarifications (no legacy fallback when the store is damaged)? [Consistency]
- [x] CHK013 - Is "a read never waits on the lock" consistent with the import-on-read rule? [Consistency, Spec §Edge Cases, Clarifications]
- [x] CHK014 - Do the user stories, FR-012 and the anchor decision agree that no consent is stored inside the song (only a non-secret anchor)? [Consistency, Spec §FR-012]
- [x] CHK015 - Is the revocation behaviour consistent between FR-005, FR-007, FR-008 and the Edge Cases (markers kept, legacy key removed)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 - Is every success criterion countable (directions, grants, songs, recorders)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK017 - Does every user story have Given/When/Then scenarios and a named independent test? [Acceptance Criteria, Spec §User Stories]
- [x] CHK018 - Is the test that proves each success criterion named? [Traceability, Spec §SC, plan Testing]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are requirements defined for concurrent recorders and for a writer killed while holding the lock? [Coverage, Spec §FR-014, plan]
- [x] CHK020 - Is the dry-run behaviour specified (no write, no anchor, no import)? [Coverage, Spec §Edge Cases]
- [x] CHK021 - Is the case of a song id minted again by a pinned run covered? [Coverage, Spec §User Story 3]
- [x] CHK022 - Are session-only window grants explicitly kept out of the store and out of CLI output? [Coverage, Spec §FR-005, US1 scenario 3]
- [x] CHK023 - Is the behaviour for a song that cannot be written (read-only, in-memory) during an import specified? [Coverage, Clarifications]

## Non-Functional, Dependencies and Rules

- [x] CHK024 - Are the constitution rules restated: offline default, no silent provider switch, no automatic resend, Qt-free core, no credentials in the workspace? [Non-Functional, Spec §FR-015, §FR-011]
- [x] CHK025 - Is it required that tests never touch the person's real store? [Assumption, Spec §Assumptions]
- [x] CHK026 - Is the regeneration of every affected golden (parity report, CLI reference, catalogs, action audit) through its update path required? [Completeness, Spec §FR-016]
- [x] CHK027 - Are byte-identical outputs of unrelated commands required? [Consistency, Spec §FR-017]
- [x] CHK028 - Are out-of-scope items stated (no CLI revoke, no window song-grant UI)? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; the feature agent reviews each item before `/speckit-analyze`.
- Review 2026-12-06 (feature agent): 28/28 met after spec fixes: CHK007 (marker key format aligned with the data
  model), CHK008 (damaged store/row defined in FR-009), CHK009 (5 s in FR-014), CHK014 (FR-012 names the anchor),
  CHK015 (revoke-all clears legacy keys in FR-005), CHK018 (tests per success criterion), CHK019 (stale lock in
  FR-014), CHK023 (in-memory song in Clarifications). The other 20 items were met as written.
