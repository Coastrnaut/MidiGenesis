# Build Requirements Quality Checklist: Located harmony and cadence checkers

**Purpose**: Unit tests for the requirements of MG-753 (build domain set: completeness, clarity, consistency, error and
exit-code semantics, traceability, constraints)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature (out of scope per
preamble P2).

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
work is complete. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases (hard negatives, no chord map, unknown span, undefined key)? [Completeness, Spec §User Stories]
- [x] CHK002 Are both modes' inputs stated exhaustively (what each mode reads and what it must never read)? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK003 Are the realised span bounds defined for every case (bass sounding, bass resting, phrase end at tick 0, adjacent phrase ends, song end)? [Completeness, Spec §FR-006, §Edge Cases]
- [x] CHK004 Is the labeller's candidate set, eligibility, scoring, tie-break order and reason order fully specified? [Completeness, Spec §FR-007]
- [x] CHK005 Is the planted ambiguous span set specified with at least one span per `unlabelled` reason and one `unknown` span? [Completeness, Spec §FR-008]
- [x] CHK006 Is the derivation of phrase ends from section ends specified per mode, including the not-found case? [Completeness, Spec §FR-010]
- [x] CHK007 Is the voice order for songs without a declared order specified and recorded in the report? [Completeness, Spec §FR-011]
- [x] CHK008 Is the complete not-applicable vocabulary listed with rule-level vs location-level placement? [Completeness, Spec §FR-011a]

## Requirement Clarity

- [x] CHK009 Are "unambiguous development-split span" and "planted ambiguous span" defined so that the test set is countable? [Clarity, Spec §Terms]
- [x] CHK010 Are success criteria quantified (31/31 passages, 100% spans, byte-identical reports)? [Clarity, Spec §SC-001..SC-005]
- [x] CHK011 Is "coverage" and the coverage floor defined numerically with its default? [Clarity, Spec §FR-007]
- [x] CHK012 Is "the declared key in effect at the phrase end" defined when keys change mid-song or the key is not declared? [Clarity, Spec §FR-004, §Edge Cases]
- [x] CHK013 Is "the realised mode ignores the chord map" stated as a verifiable byte-identity property rather than an intent? [Clarity, Spec §US2]
- [x] CHK014 Is the role of `classifyCadence` (family only, frozen table decides the subtype) stated without ambiguity? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK015 Do the FRs agree with the Clarifications (key source per mode, phrase-end source, offline)? [Consistency, Spec §Clarifications]
- [x] CHK016 Do the plan Assumptions (coverage floor, span bounds, voice order, candidate set, tie-break) agree with FR-006, FR-007 and FR-011? [Consistency, Plan §Assumptions]
- [x] CHK017 Is the classification consistent with frozen definitions section 11 row order and reasons, and the finding shape with section 15? [Consistency, Spec §FR-002, §FR-003]
- [x] CHK018 Is US2 scenario 3 consistent with FR-004 (the chord-map mode reads bass and top from the notes, so only inner voices are perturbed)? [Consistency, Spec §US2]
- [x] CHK019 Do the plan's test approach and the spec's acceptance scenarios name the same fixture sets and counts (31 passages, 62 spans, 24 R6-004 songs)? [Consistency, Plan §Test approach]

## Error and Exit-Code Semantics

- [x] CHK020 Is it stated that the feature adds no command line and no exit code, and that verdicts are result data (R6-061 classes unchanged)? [Spec §FR-014]
- [x] CHK021 Is the single error code (`cadence.key_not_notes_only`) defined with its trigger, and is every other condition a not-applicable entry? [Spec §FR-005, Contract]
- [x] CHK022 Is the treatment of a reference oracle exit other than 0 (1, 5) defined so it never counts as a product pass or failure? [Spec §FR-017]

## Traceability

- [x] CHK023 Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §User Stories, Plan §Test approach]
- [x] CHK024 Is each named test tied to an evidence file under .autonomy/evidence/MG-753/ (command, exit code, log sha256, revision)? [Traceability, Plan §Evidence]
- [x] CHK025 Are the dependency divergence (MG-742 -> MG-725) and the predecessor pins (695fa545, 42db65f1) recorded with the re-read obligation before implement? [Traceability, Spec §Divergence note]

## Constraints

- [x] CHK026 Is the Qt-free, I/O-free core constraint stated and tied to the core-only build and `governance.qt_free_core`? [Constraint, Spec §FR-013]
- [x] CHK027 Are offline default, 0 USD and no provider call stated? [Constraint, Spec §FR-016]
- [x] CHK028 Are privacy rules stated (no credentials, personal data or absolute user paths in reports and evidence)? [Constraint, Spec §FR-016]
- [x] CHK029 Is independence rule B5 written as a binding constraint in the spec and reflected in the plan's test approach? [Constraint, Spec §FR-017, Plan §Test approach]
- [x] CHK030 Is it stated that existing behaviour (classifyCadence, metric values, goldens, frozen definitions, MG-725 fixtures) stays unchanged? [Constraint, Spec §FR-015]
- [x] CHK031 Is determinism specified (no clock, randomness or locale; byte-identical canonical JSON)? [Constraint, Spec §FR-012]

## Research rulings (added 2026-12-05)

- [x] CHK032 Is the M5 appoggiatura-at-tc false-positive class stated as a limitation with its effect on both modes and its end condition (MG-874)? [Constraint, Spec §FR-019, §Limitations]
- [x] CHK033 Is the M10 rule stated (polyphonic pad findings are diagnostics until MG-874 item 2, pop results separate, explicit pop-texture scope statement) with a testable report field and acceptance scenario? [Constraint, Spec §FR-018, §US1 scenario 10]

- [x] CHK034 Does the spec list every reading decision with its frozen-text basis or red-team finding, the matching MG-728 RD where one exists, and an honest `rd-exposed` mark? [Traceability, Spec §Reading decisions]

- [x] CHK035 Does every red-team finding (B1, M1-M6, m1-m9) have a written disposition (fixed with file, section and commit; deferred with an MG id and a spec line; or rejected with a reason), with no blocker or major open? [Traceability, redteam-dispositions.md]
- [x] CHK036 Are the realised span bounds stated as harmonic-change spans with fixtures for a held bass, a driving bass and off-grid onsets, and is the consumer rule for MG-756 and E17 stated? [Completeness, Spec §FR-006, §FR-023, §FR-024]

## Notes

- Items are evaluated in the checklist review (preamble S4.1) against spec.md, plan.md and contracts.
