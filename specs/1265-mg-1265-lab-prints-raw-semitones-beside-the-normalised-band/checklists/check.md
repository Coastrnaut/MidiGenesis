# Check Requirements Checklist: Lab prints raw semitones beside the normalised band

**Purpose**: Unit tests for the requirements of MG-1265 (raw values, raw band, formatting, AC correction, planted defect)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Is the set of metrics that get raw values defined by a rule (raw units are semitones) and listed for the committed cycles? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Are the JSON fields for the raw band and the candidate raw array named? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the Markdown forms for bands and candidate cells given as exact templates? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the check's exit codes and failure output stated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is the raw band's derivation (registry scale N from `min(1, raw / N)`) stated, with the no-match case? [Clarity, Clarifications, Edge Cases]
- [x] CHK006 - Is number formatting of raw values quantified (six significant digits, no trailing zeros; JSON full value)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the AC's "0.375" discrepancy resolved explicitly, with the asserted pairing (18 semitones beside 0.3000)? [Clarity, Assumptions, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do US1's scenarios use the same candidate (-002, collatz_melody, seed 1) as the Clarifications and research? [Consistency]
- [x] CHK009 - Is "ranking uses normalised values" consistent across Edge Cases, FR-005 and SC-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Does the acceptance test name its CTest (`catalog.lab_raw_semitones`) and fixture (replayed c04)? [Measurability, Spec §US1]
- [x] CHK011 - Is the planted defect (raw values removed) and its detection stated? [Measurability, Spec §FR-006, SC-003]
- [x] CHK012 - Is the negative case (non-semitone targets unchanged) a stated scenario? [Measurability, Spec §US1 scenario 3, SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are clamped values (raw above the scale) and unknown values covered? [Edge Case]
- [x] CHK014 - Is the case of a semitone metric without a linear scale covered? [Edge Case]

## Dependencies and Assumptions

- [x] CHK015 - Is the dependency on the registry formula text recorded as the single source of the scale? [Dependency, Research]
- [x] CHK016 - Is it stated that only semitone units are in scope and other units are a later extension? [Assumption]
