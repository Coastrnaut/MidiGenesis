# Session Key Requirements Checklist: MG-1302

**Purpose**: Requirements-quality review of the session-only key choice
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Key custody

- [ ] CHK001 Is the trigger for offering the three choices defined precisely (only a secure-store failure, unavailable or locked)? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the order and wording of the three choices specified? [Completeness, Spec §FR-001, §US1-1]
- [ ] CHK003 Is it stated that the choice is the musician's and never made automatically? [Completeness, Spec §FR-005]

## Never on disk

- [ ] CHK004 Is "on disk" defined with the set of files covered and what is out of scope? [Clarity, Spec §FR-003, §Assumptions]
- [ ] CHK005 Is it stated that no secure-store write is attempted again after the choice? [Completeness, Spec §FR-003]
- [ ] CHK006 Are settings and consent stated to be saved without key text? [Consistency, Spec §FR-008]

## Wipe lifecycle

- [ ] CHK007 Are all moments when the session key is wiped listed (quit, disconnect, forget, replacement)? [Coverage, Spec §FR-004]
- [ ] CHK008 Is the behaviour after restart defined, including what the musician is told? [Completeness, Spec §US1-3, §FR-008]
- [ ] CHK009 Is the case of the keyring becoming available later addressed? [Edge Case, Spec §Edge Cases]

## No second request

- [ ] CHK010 Is it stated that choosing sends no request and reuses the earlier key check? [Clarity, Spec §FR-006]

## Old route and MG-1300 stability

- [ ] CHK011 Is the working-keyring path required to be unchanged? [Coverage, Spec §FR-007, §US1-4]
- [ ] CHK012 Is it stated that MG-1300's two offers and its contract stay unchanged? [Consistency, Spec §FR-002, Research §R2]

## Test coverage

- [ ] CHK013 Does the acceptance test have a named failure plant that must fail? [Traceability, Spec §Traceability]
- [ ] CHK014 Are the success criteria countable (choices offered, keys known after restart, files with the key)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK015 Are mock providers required to be labelled and never counted as a real connection? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it stated what the connect window does on Enter, Esc and Cancel? [Coverage, Spec §FR-009]

Reopened 2026-12-31: the specification changed (research's sentences, the window). To be judged again by a reader.
