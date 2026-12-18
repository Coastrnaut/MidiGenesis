# Pass Check Requirements Quality Checklist: MG-3715

**Purpose**: Unit tests for the requirements of the v4 per-title pass check (the CHART rules file, term scoring, the
gate and its reasons, the fault families, determinism, the acceptance switch, offline and privacy)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done. Reviewed by the feature
agent at the lead's request (autonomous run).

## Requirement Completeness

- [x] CHK001 - Are every field, range and refusal rule of the CHART rules file specified? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Are the fault families, lane classes and on/off rule (present or absent) specified? [Completeness, Spec §FR-009, data-model]
- [x] CHK003 - Is a named gate reason defined for every gate zero of the CHART v2 definition (decision 271)? [Completeness, Spec §FR-008]
- [x] CHK004 - Are the report's fields (hashes, terms, CHART, gate reasons, faults, verdict) all listed? [Completeness, Spec §FR-004, §FR-010, data-model]
- [x] CHK005 - Are both input kinds (chart, MIDI) and how each yields metrics, sections and chords specified? [Completeness, Spec §FR-003, §FR-008, Assumptions]

## Requirement Clarity

- [x] CHK006 - Are both term-score shapes given as exact formulas with their flat parts? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the threshold comparison (≥ or >) and the CHART formula (GATE × GRADED over six families) stated unambiguously? [Clarity, Spec §FR-004, §FR-005]
- [x] CHK008 - Is note matching defined precisely enough to tell unchanged, shifted and velocity-only notes apart? [Clarity, Spec §FR-007, §FR-008]
- [x] CHK009 - Is "onset shift" bounded (a thirty-second, configurable)? [Clarity, Spec §FR-007]
- [x] CHK010 - Are the counting units of every fault family defined (per lane and bar, per pair, per note)? [Clarity, Spec §FR-009]
- [x] CHK011 - Is the genre's source (option, chart dialect, rules file), its alias resolution and its refusal defined? [Clarity, Spec §FR-006, Clarifications]

## Requirement Consistency

- [x] CHK012 - Is the families' role consistent everywhere (gate only, never graded, no credit for fewer faults)? [Consistency, Spec §US3, §FR-008, Clarifications]
- [x] CHK013 - Is the gate reason order the same in the spec and the contract? [Consistency, Spec §FR-008, contracts/target.md]
- [x] CHK014 - Do the acceptance-switch requirements avoid changing the existing rule hashes and verdicts? [Consistency, Spec §FR-013, research R8]

## Acceptance Criteria Quality

- [x] CHK015 - Can each gate reason's acceptance be measured by one planted case and one in-limit case? [Measurability, Spec §SC-003]
- [x] CHK016 - Is the threshold boundary acceptance measurable at exactly the threshold? [Measurability, Spec §SC-002]
- [x] CHK017 - Is byte identity of reruns a stated, measurable outcome? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 - Is the handling of an unknown metric value (left out of its family) covered? [Edge Case, Spec §FR-002, §FR-004, Clarifications]
- [x] CHK019 - Are invalid rules files and unreadable inputs separated from FAIL (exit 3 vs 5)? [Exception Flow, Spec §FR-012]
- [x] CHK020 - Is a gate reason with missing input (no families, no lock-check record, no v1) covered? [Edge Case, Spec §FR-008, Edge Cases]
- [x] CHK021 - Are silent lanes and empty v1 lane-sections covered by the register and note-count guards? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Offline

- [x] CHK022 - Is a time target stated for one title's check? [Non-Functional, Spec §SC-007]
- [x] CHK023 - Is it stated that no corpus is read and no value is computed from a corpus at check time? [Constraint, Spec §FR-001, §SC-006]
- [x] CHK024 - Is the Qt-free, network-free core stated as a requirement (constitution-mandated)? [Constraint, Spec §SC-006]
- [x] CHK025 - Are the shipped rules files required to be labelled synthetic and free of corpus values? [Assumption, Spec §FR-014]

## Genre independence

- [x] CHK026 - Is it required that no genre, term, role, alias or lane name is built into the check? [Completeness, Spec §FR-001a]
- [x] CHK027 - Is the mismatch refusal specified with its code and exit? [Clarity, Spec §FR-006, contracts/target.md]
- [x] CHK028 - Is a measurable outcome given for two genres with different term lists? [Measurability, Spec §SC-008]

## Decision 271 (CHART v2 definition)

- [x] CHK029 - Are family scores, GRADED, unknown terms and dropped families defined without gaps? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK030 - Is the 0.5 floor stated with its boundary (a score of exactly 0.5 kept)? [Clarity, Spec §FR-002]
- [x] CHK031 - Is the frozen definition cited by sha256 without copying its contents or dataset numbers? [Traceability, Spec Input]
- [x] CHK032 - Are open items of the definition (hook returns count, section 6 agents' view, section 9) named as outside or open? [Gap, Spec Clarifications, Assumptions]
- [x] CHK033 - Are amendment 1's code needs (unstable terms as gates, dropped families, edit gates callable on (parent, child)) traced to requirements? [Traceability, Spec §FR-004, §FR-015, Clarifications]

## Notes

- Re-reviewed after owner decision 271 (CHART v2 definition); items 8, 9, 11 and 26 rewritten to the new spec.
- Re-reviewed after owner decision 270 (one CHART = graded mean × gate); every item re-read against the rewritten spec.
- Items are ticked only after the review against spec.md, plan.md, research.md, data-model.md and contracts/target.md.
