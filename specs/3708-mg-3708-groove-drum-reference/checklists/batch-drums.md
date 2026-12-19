# Requirements Quality Checklist: Drum-part mode and the Groove funk drum reference

**Purpose**: Unit tests for the requirements of MG-3708 (drum-part mode, windows, drum map, statistics method, statistics
file privacy and attribution, descriptive-only rules)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the drum part defined by an explicit, checkable track rule (channel and role)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is it stated what happens to non-drum tracks, control events, sections, tempo, meter and metadata in the extract? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the drum map file format (fields, drop marker, comments, CRs, duplicates) fully specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the window boundaries, the song length in bars and the fate of the trailing partial window defined? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 - Is the treatment of sections inside a window specified? [Gap, Spec §Clarifications]
- [x] CHK006 - Are the part-mode table columns and their cell values for failed rows specified? [Completeness, Spec §FR-005]
- [x] CHK007 - Are the summary additions named with their null cases? [Completeness, Spec §FR-007]
- [x] CHK008 - Is the funk 200 file set (which 200 files, from where) defined in the requirements, not only in the quickstart? [Gap, Spec §FR-014]
- [x] CHK009 - Is it specified which Groove table rows enter each style's statistics (status, join to the list's style)? [Gap, Spec §FR-013]
- [x] CHK010 - Are all nine metrics named exactly as registered? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK011 - Is the quantile rule named (type 7) and the bootstrap fully parameterised (cluster unit, resamples, seed, level)? [Clarity, Spec §FR-013, Clarifications]
- [x] CHK012 - Is "outside the range" defined, including values equal to a bound? [Clarity, Spec §FR-014]
- [x] CHK013 - Are ghost share and velocity gap defined with their unknown cases (no snare, no ghost, no non-ghost)? [Clarity, Spec §FR-015]
- [x] CHK014 - Is the microtiming offset defined (unit, sign, grid, 4/4 restriction) and is its SD formula stated? [Clarity, Spec §FR-015]
- [x] CHK015 - Is the Roland-to-GM map's content (which pitches drop, which map to themselves) unambiguous? [Clarity, Spec §FR-011, Clarifications]
- [x] CHK016 - Is "thin" defined numerically? [Clarity, Spec §FR-013]

## Requirement Consistency

- [x] CHK017 - Do the spec, contracts and data model agree on the part-mode column order? [Consistency, Spec §FR-005, contracts/batch-part-mode.md]
- [x] CHK018 - Is the scorer digest rule consistent between the Clarifications, FR-007 and the contract? [Consistency, Spec §FR-007]
- [x] CHK019 - Are the option dependencies (map and windows need --part; --part refuses the lead map) consistent between edge cases and the contract? [Consistency, Spec §Edge Cases]
- [x] CHK020 - Do the statistics file contents in FR-013..FR-016 match contracts/groove-statistics-file.md? [Consistency]

## Acceptance Criteria Quality

- [x] CHK021 - Is row equality with `analyze --all` stated as a cell-by-cell, objectively checkable comparison with a named extract file form? [Measurability, Spec §FR-004, SC-001]
- [x] CHK022 - Are the descriptive statistics given planted-value acceptance cases with exact expected numbers? [Measurability, Spec §SC-006, US3]
- [x] CHK023 - Is byte-identity required for tables (reruns, folders, jobs) and for the statistics file? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK024 - Are failure rows defined for a missing file, an unparseable file, an empty drum part and a part shorter than one window? [Coverage, Spec §Edge Cases]
- [x] CHK025 - Are meter changes inside a window and notes sounding across a window start addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK026 - Is a metric that is unknown in a window kept out of the statistics and counted? [Edge Case, Spec §Edge Cases, FR-013]

## Privacy, Attribution and Descriptive-only Rules

- [x] CHK027 - Is it required that no path, file name, per-file or per-window value reaches the committed file, and is that checkable? [Coverage, Spec §FR-016, SC-005]
- [x] CHK028 - Is the S1265 attribution (name, licence, citation) and every input hash required in the file? [Completeness, Spec §FR-016]
- [x] CHK029 - Is it stated that no profile, gate, score term or optimisation target reads the file, and that velocity and microtiming never steer an edit? [Completeness, Spec §FR-018, Context]
- [x] CHK030 - Is it stated that the list, counts and window tables stay outside every repository? [Completeness, Spec §FR-010, Assumptions]
- [x] CHK031 - Are the excluded items (kick-bass interlock, anticipation) stated as out of scope? [Scope, Spec §FR-015]

## Dependencies and Assumptions

- [x] CHK032 - Are the input files pinned by sha256 before any statistic? [Dependency, Spec §Inputs]
- [x] CHK033 - Is the assumption that the funk 200 drums are on channel 10 and already GM stated? [Assumption, Spec §Assumptions]
- [x] CHK034 - Is the predecessor (MG-3703 table and its byte-identity) named? [Dependency, Spec §FR-006, Input]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
