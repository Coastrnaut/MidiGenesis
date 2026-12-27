# Session Record Checklist: privacy and durability (MG-4207)

**Purpose**: Unit tests for the requirements on what is kept with the song, how, and for how long
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement text meets the item, not that code is done. Boxes stay open
until a reader who did not write the spec judges them (lead rule 2026-12-22).

## Requirement Completeness

- [x] CHK001 - Is it stated exactly what is stored with transcripts off (the fingerprint-only record) and what is not (any text)? [Completeness, Spec §FR-001, §FR-003, §Assumptions] (reader acc0, 2026-12-23: right)
- [x] CHK002 - Is it stated which AI chains of the studio are covered (the Claude API route of the AI panel included) and which are not (Provider Studio, workbench, CLI)? [Completeness, Scope, Spec §FR-001, §Assumptions] (reader acc0, 2026-12-23: right)
- [x] CHK003 - Is the redaction applied to the kept text tied to the MG-4171 builder, tool calls and tool results included? [Completeness, Spec §FR-002] (reader acc0, 2026-12-23: right)
- [x] CHK004 - Is it stated that nothing unencrypted is ever written, including on a failed encryption? [Completeness, Spec §US3 AS1, §Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK005 - Is the expiry behaviour stated for both moments (song opened, hourly) and what the person is told? [Completeness, Spec §FR-007] (reader acc0, 2026-12-23: right)
- [x] CHK006 - Are the three empty-list reasons each given a requirement and a scenario? [Completeness, Spec §FR-006, §US2] (reader acc0, 2026-12-23: right)

## Requirement Clarity

- [x] CHK007 - Is "the session" of a recorded exchange defined (which label, how long it lasts)? [Clarity, Spec §Clarifications] (reader acc0, 2026-12-23: right)
- [x] CHK008 - Is it defined which exchange is linked when several came before one approval? [Clarity, Spec §FR-010] (reader acc0, 2026-12-23: right)
- [x] CHK009 - Is "the accepted score" defined (which version's score, which fingerprint)? [Clarity, Ambiguity, Spec §FR-010] (reader acc0, 2026-12-23: right)
- [x] CHK010 - Is "named to the person" given a place and a form? [Clarity, Spec §FR-011, §Clarifications] (reader acc0, 2026-12-23: right)
- [x] CHK011 - Is "retention of MG-4173" resolved to one value source without a second, competing setting? [Clarity, Spec §Assumptions] (reader acc0, 2026-12-23: right)

## Requirement Consistency

- [x] CHK012 - Does ledger AC-2 ("nothing is stored") agree with FR-001 (a record is stored with transcripts off), and is the reading recorded for the reviewer? [Conflict, Spec §Assumptions] (reader acc0, 2026-12-23: right)
- [x] CHK013 - Do FR-003 and the Edge Case "failed or refused exchange ... its text is kept" agree on when text exists to keep? [Consistency, Spec §Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK014 - Are the read-only rules consistent between US1 AS3, FR-005 and FR-001 (no record from a read-only instance)? [Consistency] (reader acc0, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-003 be met on platforms where nothing is kept, and is the expectation there stated? [Measurability, Spec §SC-003, §US2 AS4] (reader acc0, 2026-12-23: right)
- [x] CHK016 - Are SC-001 and SC-002 stated per exchange count so they can be checked by counting rows? [Measurability, Spec §SC-001, §SC-002] (reader acc0, 2026-12-23: right)
- [x] CHK017 - Is the personal name in SC-003 achievable with the default privacy settings, or is the planted value set stated? [Measurability, Assumption, Spec §SC-003] (reader acc0, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK018 - Is the store-unavailable case covered with "no automatic retry"? [Exception Flow, Spec §Edge Cases, §FR-011] (reader acc0, 2026-12-23: right)
- [x] CHK019 - Is a second save for the same exchange covered (one transcript per exchange)? [Edge Case, Spec §Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK020 - Is the no-song (legacy project) case covered for Tools > Transcripts? [Edge Case, Spec §Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK021 - Is a retention change for already kept transcripts covered? [Edge Case, Spec §Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK022 - Is an approval with no open exchange covered (nothing linked, approval unchanged)? [Edge Case, Spec §US5 AS2] (reader acc0, 2026-12-23: right)

## Non-Functional, Dependencies and Scope

- [x] CHK023 - Is the no-network rule stated for the whole feature? [Non-Functional, Spec §FR-012] (reader acc0, 2026-12-23: right)
- [x] CHK024 - Is the rule that MG-180 audit files get no new writer stated? [Constraint, Spec §FR-004] (reader acc0, 2026-12-23: right)
- [x] CHK025 - Is the dependency on MG-4171 (branch base) and on MG-490/491/492 named? [Dependency, Spec §Input, §Key Entities] (reader acc0, 2026-12-23: right)
- [x] CHK026 - Is the platform limit (encryption on Windows only) stated with what the person sees elsewhere? [Assumption, Spec §US2 AS4, Plan R5] (reader acc0, 2026-12-23: right)
- [x] CHK027 - Is the portable archive rule stated as unchanged MG-491 behaviour, asserted here, with "default options" defined? [Clarity, Spec §FR-008] (reader acc0, 2026-12-23: right)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- 2026-12-22 re-read by the author, item by item, against the committed spec (no box ticked; ready for a reader). The
  spec was fixed where an item was not met: CHK002 (covered chains named), CHK004 (FR-002: nothing unencrypted, also on
  failure), CHK008 and CHK009 (FR-010: which exchange, which score), CHK013 (edge case: what text a failed exchange
  keeps), CHK014 (FR-001: a read-only instance records nothing), CHK015 and CHK017 (SC-003: the planted set the
  default settings redact, and the computer that cannot encrypt), CHK026 (Windows-only encryption), CHK027 ("default
  options" defined).
