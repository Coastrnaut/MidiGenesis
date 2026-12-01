# Corruption Requirements Checklist: MG-564 Corruption recovery

**Purpose**: Reviewer-owned "unit tests for English" over spec.md and plan.md (silent corruption, recovery options, originals)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are all five damage families (song pages, stored content, backups, archives, journal) covered by requirements? [Completeness, Spec §FR-001..FR-004, FR-007]
- [ ] CHK002 - Are the recovery options for detected damage enumerated (write refusal, read-only inspection, restore as new)? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is preservation of originals and damaged copies required for every family? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "harmless" defined objectively (byte-identical stored content), not by absence of an error? [Clarity, Clarifications]
- [ ] CHK005 - Are damage positions and seeds specified so results are reproducible? [Clarity, Spec §FR-008]
- [ ] CHK006 - Is "lands on an acknowledged version" defined including the history prefix? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK007 - Are acceptance rules for accepted restores/imports consistent with the no-silent rule for song files? [Consistency, Spec §FR-003, FR-004]
- [ ] CHK008 - Is the "no in-place repair" non-goal consistent with the recovery options? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-005 countable from test output? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are header damage, unused-space damage and container-field damage addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is a journal cut inside the first frame addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Are crafted forgeries that recompute checksums explicitly out of scope with a pointer to MG-354? [Assumption, Spec §Assumptions]

## Non-Functional Requirements

- [ ] CHK013 - Is the no-network property stated for every recovery path? [Gap]
- [ ] CHK014 - Is the honesty rule for undetected non-music records stated (count as silent, not harmless)? [Clarity, Spec §Assumptions]
- [ ] CHK015 - Is keyboard/accessibility impact stated (no new UI)? [Coverage, Spec §Non-goals]

## Dependencies and Assumptions

- [ ] CHK016 - Are the reused detection layers (MG-321, MG-335, MG-337, MG-347..349, MG-353/354) referenced? [Traceability, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
