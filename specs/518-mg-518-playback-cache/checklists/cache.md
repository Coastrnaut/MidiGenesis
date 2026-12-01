# Cache Requirements Quality Checklist: MG-518 Playback cache

**Purpose**: Reviewer audit of the requirements quality for the rendered-audio cache (keys, invalidation on edits and proposals, bound, thread safety, regressions, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all inputs that change the rendered sound enumerated as key parts (content, instrument, region, settings, preview mix)? [Completeness, Spec §FR-001]
- [x] CHK002 Are the owner scopes listed and is their non-interchangeability required? [Completeness, Spec §FR-002]
- [x] CHK003 Are invalidation triggers defined for each source of change (edit, instrument change, proposal replace/apply/reject/revise)? [Completeness, Spec §FR-004, §FR-005, §Clarifications]
- [x] CHK004 Is the behaviour for render failures specified (not cached, error unchanged)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "revision" defined precisely (hash of the canonical rendered content) and its relation to the workspace revision stated? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the memory bound quantified with a default and an eviction order? [Clarity, Spec §FR-006]
- [x] CHK007 Is "instrument identity" defined for every backend, including one without a stable name? [Clarity, Spec §Edge Cases, §Assumptions]

## Requirement Consistency

- [x] CHK008 Are the MG-512 transport semantics (same key and fresh means no reload; stale material never plays) consistent with cache reuse? [Consistency, Spec §US1, §US2]
- [x] CHK009 Is the MG-517 meter invalidation rule consistent with audio reused from the cache? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 measurable by automated tests without an audio device? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK011 Is behaviour defined for eviction of audio that is currently playing? [Edge Case, Spec §Clarifications]
- [x] CHK012 Are concurrent GUI and worker access requirements stated? [Coverage, Spec §FR-008]
- [x] CHK013 Are region keys distinguished from whole-song keys? [Edge Case, Spec §Edge Cases]

## Invariants, Privacy, Network and Durability

- [x] CHK014 Is it explicit that the cache is never a source of truth and never changes the song, locks or revision? [Completeness, Spec §FR-011, §Dependency]
- [x] CHK015 Is it explicit that nothing is persisted (no unreleased audio written to disk) and no network is used? [Completeness, Spec §FR-011, §Assumptions]

## Human Control, Accessibility and Evidence

- [x] CHK016 Is it stated that the cache has no new UI (so no new keyboard or accessibility surface), with observability through statistics? [Gap, Spec §FR-010]
- [x] CHK017 Is prior regression coverage (edit re-renders; transport tests) required to keep passing? [Coverage, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK009, CHK016 and CHK017 were gaps. The plan now states that MeterService uses `loadCount()` as its generation, that there is no new UI, and that the existing studio and transport tests must keep passing. Boxes remain for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured-only meters, bounded keyed cache, worker streaming with underrun counts and stuck-note-free audition cross-checked against tests.
