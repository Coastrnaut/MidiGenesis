# Secret handling Checklist: The key shape is checked at every write of a Claude key

**Purpose**: Review whether the requirements about storing, reading and refusing a key are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer judged the requirement text to be good. It does not say that code exists.

## Requirement Completeness

- [x] CHK001 Is every route that writes a Claude key named in the requirements? [Completeness, Spec §FR-002, §FR-003] — FR-002 names settings page, Models panel, connect dialog, key ring, old settings file; FR-003 the two commands and the key file. Compared with every store write in src: ai_account, panels, claude_connect_service, key_ring_vault, providersettings, the command vault; none is missing
- [x] CHK002 Is every route that reads a stored key for a request named? [Completeness, Spec §FR-006] — FR-006: store, key ring, key file, developer variable; the connect and "Test key" checks run the full check since MG-1300
- [x] CHK003 Is the content of the full check listed, so that a weaker copy can be recognised? [Completeness, Spec §FR-001] — FR-001 lists length, characters, provider prefixes, addresses; the exact prefixes stand in MG-1300 and the contract gives the order
- [x] CHK004 Are the addresses of the key page listed with and without the scheme? [Completeness, Spec §FR-008, US3] — FR-008 and US3 scenario 1 name both, with and without https:// and in any letter case

## Requirement Clarity

- [x] CHK005 Is "the old key stays" defined precisely enough to be compared? [Clarity, Spec §FR-004] — FR-004 "byte for byte unchanged" for key, ledger and file; SC-001 adds 0 writes
- [x] CHK006 Is "never the value" measurable, including a part of the value? [Measurability, Spec §FR-005, §SC-003] — SC-003 sets the limit at a part of 8 characters
- [x] CHK007 Is the difference between "no key stored" and "stored but not usable" defined? [Clarity, Spec §FR-007] — FR-007 and US2 scenarios 4 and 5; codes cred.none and the reason codes in data-model.md

## Requirement Consistency

- [x] CHK008 Does the exception for the connect rollback fit the rule for every write? [Consistency, Spec §FR-002, Edge Cases] — FR-002 names it as the only exception and the edge case says why; story 2 keeps the restored value from being used
- [x] CHK009 Is the rule for tokens of compatible servers free of conflict with the rule for Claude keys? [Consistency, Spec §FR-009] — FR-009 and the edge case with the hf_ token; Clarification 2 says where the line runs
- [x] CHK010 Do the reason codes of the routes fit the codes that exist? [Consistency, Spec §FR-010] — FR-010 keeps the four old codes and adds two; data-model.md has the table

## Scenario and Edge Case Coverage

- [x] CHK011 Is it stated what happens to a wrong value that is already stored? [Coverage, Spec §US2, Clarifications] — US2 and Clarification 3: left in place, never sent, named
- [x] CHK012 Is it stated what a person with another endpoint address and a foreign key experiences? [Coverage, Clarifications] — Clarification 1 and an edge case: refused there too, told that the key is not usable; the report names this change
- [x] CHK013 Is a refused line within an import covered? [Edge Case, Clarifications] — Clarification 5 and an edge case
- [x] CHK014 Is it stated what the feature does not find, so that nobody trusts the check too far? [Assumption] — Assumptions: shape, not validity

## Acceptance Criteria Quality

- [x] CHK015 Is the planted fault named, with the tests that must fail? [Measurability, Spec §SC-004] — SC-004 names the length and character check alone and the tests of every write route and the read
- [x] CHK016 Is a test in the person's way required for each route a person can reach? [Coverage, Spec §SC-005] — first reading failed: the connect dialog and the account saves were missing in SC-005; added
- [x] CHK017 Is a later route that goes around the common step covered by a requirement? [Gap, Spec §FR-002] — FR-002, last sentence, requires the source check
