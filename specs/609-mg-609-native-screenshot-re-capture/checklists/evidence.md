# Evidence and Safety Requirements Checklist: Native screenshot re-capture

**Purpose**: Reviewer-owned unit tests for the MG-609 requirements (manifest, coverage, honesty, privacy, safety)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.
Depth: standard; audience: lead reviewer before merge. Clarifying questions resolved by defaults (autonomous rule).

## Requirement Completeness

- [ ] CHK001 - Are all manifest fields per shot (name, size, SHA-256, window/state, theme, DPI) required explicitly for Round 4 shots? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is every Round 4 surface from the brief named in the capture requirement? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the catalogue kinds that need coverage rows (and those summarized instead) defined? [Completeness, Spec §FR-006, Clarifications]
- [ ] CHK004 - Is the pending state of the MG-609 manifest before the lead's run specified? [Completeness, Spec §FR-008]
- [ ] CHK005 - Are the lead's exact capture, build and check commands required in documentation? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK006 - Is "dry-run" defined precisely enough (platform forced, no image written, output file) to be verified? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is it clear which views are captured in three themes and which in light only? [Clarity, Spec §FR-002]
- [ ] CHK008 - Is the manifest location for Round 4 unambiguous and distinct from MG-302? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Do the Round 4 requirements keep the MG-302 manifest rules (budget, blank, path leaks) unchanged? [Consistency, Spec §FR-007]
- [ ] CHK010 - Is the owner review wording consistent ("owner-pending (MG-609)") across spec, docs and manifest rules? [Consistency, Spec §FR-008, §SC-006]
- [ ] CHK011 - Are the 18 surface ids consistent with the MG-608 gate surface list? [Consistency, Spec §SC-001]

## Acceptance Criteria Quality

- [ ] CHK012 - Can "coverage reasons for anything missing" be verified objectively (non-empty reason per uncaptured item)? [Measurability, Spec §SC-002]
- [ ] CHK013 - Is the self-test's defect set defined so "100% detected" is measurable? [Measurability, Spec §SC-004]
- [ ] CHK014 - Is the dry-run duration bound stated? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are mock-only connection states (found, not found, failure, empty key) required and labelled mock? [Coverage, Spec §Edge Cases, §FR-005]
- [ ] CHK016 - Are blank captures, hangs (watchdog/timeout) and file-picker privacy addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is behaviour for unreachable catalogue items (reachable_today false) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is a hash mismatch between raw PNG and record specified as a build failure? [Exception Flow, Spec §US2]

## Non-Functional (Safety, Privacy, Honesty)

- [ ] CHK019 - Is it required that no agent or CTest shows a window or runs the native capture? [Safety, Spec §FR-004, Clarifications]
- [ ] CHK020 - Is "no network" defined (no network object, no socket, no loopback server, no key)? [Security, Spec §FR-005]
- [ ] CHK021 - Are registry snapshot/restore and the 15-minute timeout kept as requirements? [Reliability, Spec §FR-010]
- [ ] CHK022 - Is it explicit that dry-run output is never presented as native captures? [Honesty, Spec §Non-goals]
- [ ] CHK023 - Are path-leak rules applied to plan files, manifests and READMEs? [Privacy, Spec §FR-008, §FR-009]

## Dependencies and Assumptions

- [ ] CHK024 - Is the dependency on MG-608 entry points and on the ia-catalogue current state documented? [Dependency, Plan §Design]
- [ ] CHK025 - Is the assumption that the lead captures with the owner's agreement recorded as a blocker for acceptance? [Assumption, Spec §Assumptions]

## Notes

- Reviewer-owned; left unchecked by the agent.
