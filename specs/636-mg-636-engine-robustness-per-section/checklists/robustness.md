# Requirements Quality Checklist: MG-636 Engine robustness per section

**Purpose**: Reviewer audit of the requirements for per-section engine fallback and catalogue limits
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is
done. `/speckit-implement` reads this state but never changes the markers. Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Are both whole-song writers (MGL compile and the song engine) named as fallback sites, and are all other engine call sites explicitly excluded? [Completeness, Spec §FR-001, §FR-004, §FR-013]
- [x] CHK002 - Does the spec list every field an announcement must carry (section, track, requested engine, fallback engine or none, error code and message)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the behaviour defined when every fallback engine also fails? [Completeness, Spec §FR-003]
- [x] CHK004 - Are both limits (minimum section bars, minimum register span) required for every registered engine, including drum engines that ignore the register? [Completeness, Spec §FR-008]
- [x] CHK005 - Is the measurement method required to be documented next to the limits? [Completeness, Spec §FR-009]
- [x] CHK006 - Is an opt-out restoring the previous error defined for callers that measure raw plan validity? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is "short section" defined by measurement (minimum bars) rather than by a fixed number? [Clarity, Spec §FR-008]
- [x] CHK008 - Is the probe context (key, tempo, metre, progression, seed, parameters) stated precisely enough to reproduce the limits? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is the severity of the announcement fixed (warning) and its effect on exit codes stated? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is the fallback chain's selection rule stated (measured 1 bar, smallest span) rather than left to judgement? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK011 - Is the byte-identity requirement consistent with the fallback running only on the failing path (no pre-emptive skipping)? [Consistency, Spec §FR-005, §Non-Goals]
- [x] CHK012 - Is the provenance rule consistent: the track keeps the requested engine while the source map names the fallback? [Consistency, Spec §FR-012]
- [ ] CHK013 - Are the announcement wordings consistent between the MGL warning and the song-engine report? [Consistency, Spec §FR-002, §FR-004]

## Acceptance Criteria Quality

- [x] CHK014 - Can "never fails because of one short section" be verified objectively (all `af_*` engines on a 2-bar section)? [Measurability, Spec §SC-001]
- [x] CHK015 - Is "the catalogue lists the limits" measurable (100% of engines, freshness test)? [Measurability, Spec §SC-002]
- [x] CHK016 - Is "every fallback is announced" measurable as zero silent fallbacks (one warning per fallback cell)? [Measurability, Spec §SC-004]
- [x] CHK017 - Is the regression criterion (zero fixture hash changes) stated with the fixture sets it covers? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are engine failures in every section of a track covered (one announcement per cell)? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Are custom registries without the chain engines covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are theme, phrase, muted and PATCH cells explicitly unaffected? [Coverage, Spec §Edge Cases]
- [x] CHK021 - Are note-limit and section clipping rules stated to apply to fallback output? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is determinism of the fallback for a fixed plan, seed and registry required? [Coverage, Spec §FR-007]

## Lock, revision, durability and human control

- [x] CHK023 - Is it stated that locked tracks, locked notes and locked sections keep their existing merge behaviour under fallback? [Coverage, Spec §Edge Cases]
- [x] CHK024 - Is it stated that the compile result still flows through the existing durable workspace commit (no new mutable score, no revision change semantics)? [Consistency, Plan §Thread/transaction]
- [x] CHK025 - Is the user able to see and act on a fallback (warning text names the measured minimums as a fix hint)? [Coverage, Contract §MGL compile]

## Non-Functional: network, privacy, accessibility, performance, evidence

- [x] CHK026 - Is it required that the feature makes no network or provider contact and stays in the Qt-free core? [Completeness, Spec §NFR-001, §NFR-003]
- [x] CHK027 - Is it stated that announcements carry no user data beyond plan names (privacy)? [Gap]
- [x] CHK028 - Is keyboard access addressed (no new UI; warnings appear in the existing keyboard-accessible diagnostics surfaces)? [Gap]
- [x] CHK029 - Are the measurement-time budgets quantified for the whole catalogue and for one engine? [Clarity, Spec §NFR-002]
- [x] CHK030 - Is the limitation that limits are measured in one context documented so they are not read as guarantees? [Assumption, Spec §Assumptions]
- [ ] CHK031 - Are evidence expectations (red-phase log, targeted and regression logs under .autonomy/evidence/MG-636/) stated? [Traceability, Plan §Constitution Check]

## Notes

- Gaps CHK027 and CHK028 were resolved in the spec (Non-Functional Requirements NFR-004, NFR-005).
