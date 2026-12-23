# Send Rights Requirements Checklist: MG-4036

**Purpose**: Unit tests for the requirements text of MG-4036 (privacy, consent, no resend, no silent switch, every way,
record contents, own-song bytes, planted faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. The author leaves every box open.

## Requirement Completeness

- [ ] CHK001 Does the inventory name every way that can send an opened song to a provider, and say for each whether it sends song material? [Completeness, Spec §Ways]
- [ ] CHK002 Is a requirement stated for each way that sends song material (W1..W6), naming how the person confirms? [Completeness, Spec §FR-006..FR-008]
- [ ] CHK003 Is the content of the confirmation line fully listed, and is it stated what it never holds? [Completeness, Spec §Key Entities, Contract]
- [ ] CHK004 Is the widened privacy line's promise bounded so it says no more than every way now does? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK005 Is "song identity" defined for both a song with a workspace and a song read only from a file? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK006 Is "imported material" defined without gaps, including a `source` value that is neither import kind? [Clarity, Spec §FR-002]
- [ ] CHK007 Is the lifetime of a confirmation (run, command, MCP host) stated for each way? [Clarity, Spec §Edge Cases]
- [ ] CHK008 Are the refusal codes named per place, and do the contract and the spec use the same codes? [Clarity, Spec §FR-003..FR-009, Contract]

## Requirement Consistency

- [ ] CHK009 Is the MG-3449 per-send question (W1) consistent with the per-song confirmation of W2/W3 (neither silently covering the other)? [Consistency, Spec §Clarifications, Edge Cases]
- [ ] CHK010 Is the composer session's announced offline run on refusal consistent with "no silent fallback" and with FR-010? [Consistency, Spec §FR-010]
- [ ] CHK011 Do the chain code (`send.rights_unconfirmed`) and the consent-gate code (`consent.rights_required`) agree with AC-3's wording and with User Story 3? [Consistency, Spec §FR-004, FR-005, US3]

## Acceptance Criteria Quality

- [ ] CHK012 Is each success criterion countable in an automated test with stand-ins only? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK013 Is a planted fault named per way, plus one for the chain check and one for a way declaration? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the No, close and Escape answers covered as refusals with nothing recorded? [Coverage, Spec §US5, FR-006]
- [ ] CHK015 Is a confirmation-line write failure covered for every way? [Edge Case, Spec §FR-009]
- [ ] CHK016 Is the case of a song whose material cannot be read covered as "never sent"? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the MCP host's check defined over every branch, not only main? [Coverage, Spec §FR-008]

## Privacy, Consent and Non-Functional

- [ ] CHK018 Is it stated that the material marker is never sent, shown to the model or hashed? [Privacy, Spec §FR-001]
- [ ] CHK019 Is it stated that a network grant (with or without the MG-2530 statement) is never a rights confirmation? [Consent, Spec §FR-005]
- [ ] CHK020 Is the no-resend rule stated for every way, including after a refused question? [No resend, Spec §FR-010, US5]
- [ ] CHK021 Is it stated that own-song request text, call records and consent records stay byte-identical and that stored projects replay unchanged? [Own-song bytes, Spec §FR-013, SC-004]

## Dependencies and Assumptions

- [ ] CHK022 Are the dependencies on MG-3449, MG-2530 and MG-2356 named with what this feature changes in each? [Dependency, Spec §header, FR-005, FR-012]
- [ ] CHK023 Is the per-run lifetime recorded as an assumption that a later owner decision may change? [Assumption, Spec §Assumptions]

## Notes

- The author re-read each item against the committed spec and fixed the spec where an item was not met; the boxes stay
  open for the reviewer (lead's rule of 2026-12-22, spec-handover/00-RULINGS.md).
