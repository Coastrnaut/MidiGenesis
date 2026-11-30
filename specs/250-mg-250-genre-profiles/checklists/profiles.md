# Genre Profiles Requirements Quality Checklist: MG-250

**Purpose**: Unit tests for the MG-250 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (autonomous run): depth Standard; audience lead reviewer; focus catalog completeness/distinctness and rights/regression.

## Requirement Completeness

- [x] CHK001 - Is the before-count stated with the search scope that produced it? [Completeness, Spec §Baseline]
- [x] CHK002 - Are all documented parameters of a profile (tempo range, metre, form, groove, harmony, roles, feel, sources) enumerated as required fields? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the per-family minimum stated for every family named in the scope (electronic, acoustic, jazz, classical, ambient, experimental)? [Completeness, Spec §FR-002]
- [x] CHK004 - Is a user-facing document listing every profile required, with a mechanical coverage check? [Completeness, Spec §FR-008]
- [x] CHK005 - Is a provenance note (register id or "general practice convention") required for every profile? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 - Is each of the 12 descriptor fields defined precisely enough to recompute independently (bands, rounding, engine selection order)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "distinct" quantified by a stated descriptor and threshold rather than by hash difference? [Clarity, Spec §US3, §FR-005]
- [x] CHK008 - Are "bounded" and "deterministic" quantified (bar total, MIDI ranges, time bound, byte identity)? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "general practice convention" defined so a reader knows which parameters are unsourced? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK010 - Is the "50 total" acceptance consistent with "at least 40 additional" and the 10-entry historical baseline? [Consistency, Spec §SC-001]
- [x] CHK011 - Is keeping the historical list at 10 consistent with "50 total profiles" (two lists, one catalog)? [Consistency, Spec §Clarifications]
- [x] CHK012 - Is the no-new-strategy constraint consistent with the requirement that every profile has distinct engines/roles? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK013 - Can the no-artist-cloning rule be objectively checked (forbidden-phrase list, no proper names)? [Measurability, Spec §FR-006]
- [x] CHK014 - Are the closest-pair report and minimum distance required outputs of the distinctness check? [Measurability, Spec §US3]
- [x] CHK015 - Is the time bound stated as measured evidence rather than an invented figure? [Measurability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are non-4/4 metres (2/4, 3/4, 6/8, 9/8, 12/8, 7/8) covered by explicit requirements? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Are unknown ids, out-of-range tempi and role-subset requests specified for new profiles? [Coverage, Spec §Edge Cases, §US4]
- [x] CHK018 - Is behaviour specified for the GUI genre list, which is out of scope? [Coverage, Spec §Assumptions]

## Non-Functional, Dependencies and Constraints

- [x] CHK019 - Are offline operation and absence of networking stated for this feature (no source fetch, no provider)? [Non-Functional, Spec §Assumptions]
- [x] CHK020 - Are lock invariants addressed or explicitly not applicable (profiles create new songs; no existing track is edited)? [Gap]
- [x] CHK021 - Is the Qt-free core boundary required for the catalog? [Dependency, Plan §Constitution Check]
- [x] CHK022 - Are licence constraints stated (MIT preserved, no copied music, existing-register citations only)? [Dependency, Spec §FR-006, §FR-009]
- [x] CHK023 - Is preservation of frozen baselines and fixture hashes required with a regression check? [Coverage, Spec §FR-007]
- [x] CHK024 - Is the evidence required (red log, gate run, manifest clean tree) traceable to requirements? [Traceability, Plan §Constitution Check]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the 12-field profile descriptor (every new pair differs in at least 4 fields; the frozen classical/piano_solo pair at 3 is pinned and documented), the template structural distance (minimum 0.1195 against threshold 0.10), duration windows checked against the core time map, and that the 10 historical presets and 8 historical templates are unchanged.
