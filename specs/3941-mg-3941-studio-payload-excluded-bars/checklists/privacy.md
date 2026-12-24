# Privacy and Fail-Closed Requirements Checklist: Payload inspector lists the bars left out

**Purpose**: Requirements-quality review of the listing wording, the core match, the fail-closed check, the no-rows
text and the no-send rules of MG-3941
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the wording of every row specified for each of the three reasons the core can give? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK002 - Is the single-bar versus range notation ("bar N" / "bars N-M") specified, with 1-based inclusive numbers? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK003 - Is the text shown when no bar is left out specified word for word, including how the core line follows it? [Completeness, Spec §FR-004] (reader ae11, 2026-12-23: right)
- [x] CHK004 - Are messages specified for both failure kinds (the listing cannot be made; the listing does not match the request)? [Completeness, Spec §FR-006, §FR-007] (reader ae11, 2026-12-23: right)
- [x] CHK005 - Is the behaviour without a listing source specified, so existing whole-song requests stay unchanged? [Completeness, Spec §FR-008] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK006 - Is "matches the core result" defined as equal count, order, reason, track and bars, plus the core text unchanged? [Clarity, Spec §US1-3, §SC-001] (reader ae11, 2026-12-23: right)
- [x] CHK007 - Is it clear which track name appears in a row (the request's own reference, not the song's track name)? [Clarity, Spec §FR-002, §FR-009] (reader ae11, 2026-12-23: right)
- [x] CHK008 - Is it clear what the list shows in a failure state (no rows) so a stale list is never left on screen? [Clarity, Spec §FR-006, §FR-007] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK009 - Do the spec, the data model's state table and the contract's texts give the same five states and the same Send rule? [Consistency, data-model.md, contracts/excluded-bars-section.md] (reader ae11, 2026-12-23: right)
- [x] CHK010 - Is the clarified rule "a listing without the request's context fails closed" reflected in both the FR and the contract? [Consistency, Spec §Clarifications, §FR-006] (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK011 - Is re-reading the listing on each sharing toggle required, since track references can change with the track-name choice? [Coverage, Spec §FR-005, §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK012 - Is a large listing (many rows) addressed with a measurable outcome? [Edge Case, Spec §SC-006] (reader ae11, 2026-12-23: right)

## Non-Functional (Privacy, No Send, Accessibility)

- [x] CHK013 - Is it stated that the listing, the check and a refresh make no outbound connection and change no payload byte? [Privacy, Spec §FR-010, §SC-005] (reader ae11, 2026-12-23: right)
- [x] CHK014 - Is it stated that the section carries no notes or names beyond the request's references and is not logged? [Privacy, Spec §FR-009] (reader ae11, 2026-12-23: right)
- [x] CHK015 - Is it stated that the payload text stays exactly the rendering of the bytes sent? [Integrity, Spec §FR-012] (reader ae11, 2026-12-23: right)
- [x] CHK016 - Are keyboard reach and the assistive-technology name and description of the section specified? [Accessibility, Spec §FR-011] (reader ae11, 2026-12-23: right)

## Dependencies and Assumptions

- [x] CHK017 - Is the dependency on the core listing and check (unchanged, MG-2531) and the absence of a studio caller today documented? [Assumption, Spec §Assumptions, research.md R4] (reader ae11, 2026-12-23: right)

## Notes

- Reviewed 2026-12-22 against spec, plan, data-model and contract. Fixes made during review: FR-006/FR-007 now say the
  list shows no rows in a failure state (CHK008); FR-009 now says the section is not logged (CHK014); SC-006 added for
  a 40-row listing (CHK012).
