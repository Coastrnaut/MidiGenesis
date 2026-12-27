# Containment Requirements Quality Checklist: MG-2534

**Purpose**: Unit tests for the requirements of response containment (no partial write, role policy, route coverage, correction offer, repair bound, old route, zero outbound tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Is every part of the song that must stay unchanged after a refusal listed (head, branches, note identities and values, locks)? [Completeness, Spec §FR-004]
- [x] CHK002 Is every provider route that must appear in the route table named? [Completeness, Spec §US3, §FR-001]
- [x] CHK003 Are both refusal points for a critique-only role (result patch and propose tool) required? [Completeness, Spec §FR-006]
- [x] CHK004 Are the actions of a correction offer and who may choose each one specified? [Completeness, Spec §FR-008, §FR-009]

## Requirement Clarity

- [x] CHK005 Is "critique-only role" defined in observable terms (which profiles)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "lock map" defined (which lock kinds)? [Clarity, Spec §Assumptions]
- [x] CHK007 Is "no partial apply" stated as whole-or-nothing with a concrete position of the bad entry? [Clarity, Spec §FR-005, §US1]
- [x] CHK008 Is the repair bound quantified in sends and tied to the configured attempt limit? [Clarity, Spec §FR-010, §US5]

## Requirement Consistency

- [x] CHK009 Is the unknown-role old route consistent between the user story, the FR and the edge cases? [Consistency, Spec §US2, §FR-007]
- [x] CHK010 Is the "ask again" stale rule consistent between Clarifications, Edge Cases and the data model? [Consistency]
- [x] CHK011 Do the refusal codes in the spec match the contract table? [Consistency, contracts/response-containment.md]

## Acceptance Criteria Quality

- [x] CHK012 Are SC-001..SC-006 each measurable with a count or a byte comparison? [Measurability, Spec §SC]
- [x] CHK013 Does every AC-1..AC-6 trace to a story, an FR and an SC? [Traceability, Spec §Traceability]

## Scenario Coverage

- [x] CHK014 Are isolation denials, ingestion-check denials and truncation all covered as refusal kinds? [Coverage, Spec §US1]
- [x] CHK015 Is the accepted path (critic summary only) kept as a scenario so the policy does not over-refuse? [Coverage, Spec §US2]
- [x] CHK016 Are routes without an HTTP redirect surface handled explicitly rather than skipped? [Coverage, Spec §US3]

## Edge Case Coverage

- [x] CHK017 Are a redirect without a Location header, a role with read/analyze tools only, and a decided offer addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK018 Is it required that issue lines and offers never contain model text, prompts or credentials? [Privacy, Spec §FR-008, §FR-011]
- [x] CHK019 Is it required that tests make zero outbound connections and use mocks or planted loopback servers only, and that mocks never count as real models? [Security, Spec §FR-011, §Edge Cases]
- [x] CHK020 Is it required that "ask again" goes through consent and outbound display with no automatic resend, switch or fallback? [Safety, Spec §FR-009]

## Dependencies & Assumptions

- [x] CHK021 Are the predecessor behaviours that must stay unchanged (MG-489, MG-362 tests) named? [Dependency, Spec §SC-006]
- [x] CHK022 Is the GUI display marked as a proposed split rather than in scope? [Scope, Spec §Assumptions]

## Review notes (2026-12-22, slot 2, per item, before implement)

- CHK001: FR-004 lists head, branch list, note identities and values, lock map; data-model SongFingerprint matches.
- CHK002: US3 names seven routes; data-model ProviderRouteRow lists the same seven ids.
- CHK003: FR-006 names both (result patch `ingest.role_action`, propose call `orch.songtool.not_permitted`).
- CHK004: FR-008 (three actions), FR-009 (only the person chooses ask again); US4 scenario 3 for agents and the system.
- CHK005: Clarifications Q1 (built-in profiles marked as not proposing; the four kinds named).
- CHK006: Assumptions (track, chord, section, note and region locks).
- CHK007: FR-005 whole or nothing; US1 scenario 3 puts the bad entry at the 31st of 40.
- CHK008: US5 scenarios 1-2 (limit 2, exactly 2 sends); contract Guarantees (at most maxAttempts - 1 repairs).
- CHK009: US2 scenario 4, FR-007 and Edge Cases agree (unknown id: MG-362 and MG-489 checks only).
- CHK010: Clarifications Q3, Edge Cases and data-model CorrectionOffer transitions all say head == base, else `ws.service.stale`.
- CHK011: every code in the spec is in the contract table; the truncation codes were unnamed and are now named in US1
  scenario 4 and the contract (`structured.truncated`, `ingest.provider`), fixed in this review.
- CHK012: SC-001..SC-005 are 100% or exact send counts; SC-006 is pass/fail of named suites.
- CHK013: Traceability maps AC-1..AC-6 to stories, FRs and SCs.
- CHK014: US1 scenarios 1 (isolation), 2 (ingestion checks), 3-4 (schema, truncation).
- CHK015: US2 scenario 3 (summary only is accepted).
- CHK016: US3 scenario 3 and data-model `redirect_surface` false for the CLI and MCP rows.
- CHK017: Edge Cases (no Location header; read/analyze tools keep working; decided offer `orch.correction.decided`).
- CHK018: FR-008 (fixed lines, never model text); data-model CorrectionOffer holds code, lines, actions, base token and
  a hash only, no prompt or credential; FR-011 (no stored prompts, responses or credentials).
- CHK019: FR-011 (mocks, replays, loopback only; no credential read); Edge Cases (mock labelled, never a real model).
- CHK020: FR-009 (ordinary consent, budget and outbound display; no automatic resend, switch or fallback).
- CHK021: SC-006 names the MG-489 and MG-362 tests; plan Technical Context lists them.
- CHK022: Assumptions (studio display is a GUI split, proposed new id); plan Splits.
