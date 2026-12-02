# Review Checklist: MG-586 Start screen

**Purpose**: Reviewer-owned requirements-quality checks before the gate
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement quality satisfied, not that the work is done.
Generated unchecked; `/speckit-implement` reads but never changes these markers. Depth: standard; audience: lead.

## Requirement Completeness

- [ ] CHK001 - Are the three choices, their order, default focus and the recommended marker all specified? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the "composing state" defined precisely enough to be detected by automation? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are the show/hide conditions on launch listed exhaustively (song open, don't show again, smoke)? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK004 - Are the per-user keys, value formats and damaged-value rules specified? [Completeness, Spec §Clarifications, data-model]
- [ ] CHK005 - Are all connection outcomes (connected, cancelled, failed, not available) given a defined screen behaviour? [Completeness, Spec §US1-2, Edge Cases]

## Requirement Clarity

- [ ] CHK006 - Is "action" defined so the 3-action limit cannot be met by redefining what counts? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "connection state shown" specified with the exact words per state? [Clarity, data-model]
- [ ] CHK008 - Is the seam contract explicit that the flow, not the screen, contacts providers and only after the MG-585 policy allows it? [Clarity, contracts]

## Requirement Consistency

- [ ] CHK009 - Are the start screen's offline announcement and the MG-585 announcement the same text source? [Consistency, Spec §FR-004]
- [ ] CHK010 - Is the MG-539 first-run focus behaviour consistent with the start screen taking focus first? [Consistency, Spec §FR-012]
- [ ] CHK011 - Is the dialog choice consistent with MG-584's parallel tab reorganisation (no shared layout ownership)? [Consistency, research §1]

## Acceptance Criteria Quality

- [ ] CHK012 - Is SC-001 measurable for both paths with stated counts (AI <= 3, offline 1)? [Measurability, Spec §SC-001]
- [ ] CHK013 - Is the use of a mocked connection flow in the AI-path measurement disclosed as a mock, not a real provider? [Acceptance Criteria, Spec §Assumptions]
- [ ] CHK014 - Is SC-004 (zero outbound connections with the screen shown) tied to the MG-585 probe? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are empty and missing recent entries specified (no unlabeled empty list; missing cannot be opened)? [Coverage, Spec §US3]
- [ ] CHK016 - Is Escape/Close behaviour (no choice recorded, offer stays pending) specified? [Edge Case, Spec §FR-008a]
- [ ] CHK017 - Is the case "no connection flow registered yet" specified honestly (no fake connection)? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Are damaged and over-long recent lists addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK019 - Are keyboard order and accessible names required for 100% of controls? [Accessibility, Spec §FR-009, SC-002]
- [ ] CHK020 - Is the non-colour conveyance of "recommended" and the connection state required? [Accessibility, Spec §FR-009]
- [ ] CHK021 - Are theme requirements (tokens only, light/dark/high contrast) stated? [Accessibility, Spec §FR-010]
- [ ] CHK022 - Are privacy limits on stored preferences (no song content, no keys) and on displayed paths stated? [Privacy, Spec §Key Entities, Assumptions]
- [ ] CHK023 - Is it stated that the screen never mutates the song (no lock or revision effects; preferences only)? [Coverage, plan §Design]

## Dependencies, Assumptions and Evidence

- [ ] CHK024 - Is the dependency on MG-585 (policy, store, probe) and on MG-587/589 (seam implementers) documented? [Dependency, Spec §Assumptions]
- [ ] CHK025 - Are regression suites named (first run, simple mode, shell parity, capability map)? [Coverage, quickstart]
- [ ] CHK026 - Is the binder divergence recorded? [Traceability, Spec §Divergences]
- [ ] CHK027 - Is a red-phase log required before implementation? [Evidence, plan §Constitution Check]

## Notes

- Items stay unchecked for the lead (agent rules).
