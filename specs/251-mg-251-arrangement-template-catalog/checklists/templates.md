# Arrangement Templates Requirements Quality Checklist: MG-251

**Purpose**: Unit tests for the MG-251 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (autonomous run): depth Standard; audience lead reviewer; focus compile/duration/alias acceptance and history preservation.

## Requirement Completeness

- [x] CHK001 - Is the before-count stated with its search scope and the properties the historical templates lack? [Completeness, Spec §Baseline]
- [x] CHK002 - Are all template fields (metre, tempo, window, sections with bars, energy and roles, aliases, sources) required? [Completeness, Spec §FR-001]
- [x] CHK003 - Are duration-band and metre coverage minimums stated numerically? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK004 - Is a user document listing ids and aliases required with a mechanical coverage check? [Completeness, Spec §FR-010]
- [x] CHK005 - Is a provenance note (register id or "general practice convention") required for every template? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "compile" defined (contiguous sections, bar totals, energies, engine acceptance)? [Clarity, Spec §US2]
- [x] CHK007 - Is "duration validated" defined with formula, tempo unit, inclusive window and independent cross-check tolerance? [Clarity, Spec §Clarifications, §FR-005]
- [x] CHK008 - Is "no duplicate aliases" defined over an explicit namespace (ids, aliases, historical names) with a name pattern? [Clarity, Spec §FR-006]
- [x] CHK009 - Is the structural distance fully specified (components, normalisation, sampling, threshold)? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK010 - Is the role-mask behaviour (FR-004) consistent with the existing energy thresholds and with historical template behaviour? [Consistency, Spec §FR-004, §FR-009]
- [x] CHK011 - Is the tempo range of templates consistent with the song engine's accepted tempo range? [Consistency, Data model]
- [x] CHK012 - Are "100 new" (scope) and "100 total" (round-2 target) both satisfied by the stated counts? [Consistency, Spec §SC-001]

## Acceptance Criteria Quality

- [x] CHK013 - Is it measurable that the duration check is not tautological (declared windows independent of computed values)? [Measurability, research.md]
- [x] CHK014 - Are typed error codes and the malformed inputs that trigger them enumerated? [Measurability, Spec §FR-008]
- [x] CHK015 - Is determinism stated as byte identity for a repeated seed? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are odd metres and 20-minute lengths covered by explicit edge cases? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is behaviour specified for roles listed in a template but missing from the preset, and preset roles absent from a template? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the effect of humanization timing offsets on the role-per-section property addressed? [Gap]
- [x] CHK019 - Is behaviour under tempo overrides (duration no longer validated) stated? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Constraints

- [x] CHK020 - Are offline operation and the absence of networking stated? [Non-Functional, Spec §Assumptions]
- [x] CHK021 - Are lock invariants addressed (locked sections keep their place via the existing planner) or declared not applicable? [Gap]
- [x] CHK022 - Is the Qt-free core boundary and the no-strategy-change constraint stated? [Dependency, Plan §Constitution Check]
- [x] CHK023 - Are rights constraints stated (generic forms, no song-specific structures, MIT preserved)? [Dependency, Spec §Non-Goals]
- [x] CHK024 - Is preservation of historical templates, presets, baselines and fixture hashes required with regression evidence? [Coverage, Spec §FR-009]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the 12-field profile descriptor (every new pair differs in at least 4 fields; the frozen classical/piano_solo pair at 3 is pinned and documented), the template structural distance (minimum 0.1195 against threshold 0.10), duration windows checked against the core time map, and that the 10 historical presets and 8 historical templates are unchanged.
